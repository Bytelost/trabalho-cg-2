/**
 * @file
 * @brief Servidor HTTP local da visualização
 */

#include "web_server.hpp"

#include "game_scene.hpp"
#include "game_motion.hpp"
#include "pipeline/pipeline.hpp"

#include <event2/buffer.h>
#include <event2/event.h>
#include <event2/http.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace {

/**
 * @brief Caminho HTTP, tipo de mídia e conteúdo de uma resposta fixa
 */
struct Route {
    const char* path;
    const char* contentType;
    std::string body;
};

using Routes = std::array<Route, 4>;

/**
 * @brief Rotas e cena persistente acessadas pelo callback do servidor
 */
struct ServerContext {
    const Routes& routes;
    GameScene& scene;
};

/**
 * @brief Converte o framebuffer da cena para o formato RGBA do Canvas
 * @param frame Quadro renderizado pelo backend
 * @return Sequência de bytes RGBA em ordem de varredura com alfa igual a 255
 */
std::string encodeFrame(const fillpoly::Framebuffer& frame) {
    // Converte os canais calculados para bytes na ordem esperada pelo Canvas
    std::string rgba;
    rgba.reserve(frame.colors.size() * 4);
    const auto byte = [](double value) {
        return static_cast<char>(std::lround(std::clamp(value, 0.0, 1.0) * 255.0));
    };
    for (const auto& pixel : frame.colors) {
        rgba.push_back(byte(pixel.red));
        rgba.push_back(byte(pixel.green));
        rgba.push_back(byte(pixel.blue));
        rgba.push_back(byte(1.0));
    }
    return rgba;
}

/**
 * @brief Lê um arquivo da interface que será servido em uma rota fixa
 * @param path Caminho do arquivo relativo ao diretório de execução
 * @return Conteúdo do arquivo para o corpo da resposta HTTP
 * @throws std::runtime_error Se a abertura ou transferência do conteúdo falhar
 */
std::string readAsset(const char* path) {
    // Abre em modo binário para preservar os bytes que formarão a resposta
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error(std::string("Falha ao abrir ") + path);
    }
    std::ostringstream content;
    content << file.rdbuf();
    if (!content) {
        throw std::runtime_error(std::string("Falha ao ler ") + path);
    }
    return content.str();
}

/**
 * @brief Envia o conteúdo de uma resposta pelo Libevent
 * @param request Requisição do Libevent que receberá a resposta
 * @param type Tipo de mídia informado no cabeçalho Content-Type
 * @param body Bytes enviados no corpo da resposta
 */
void sendBody(evhttp_request* request, const char* type, const std::string& body) {
    const std::unique_ptr<evbuffer, decltype(&evbuffer_free)> buffer(evbuffer_new(), evbuffer_free);
    if (!buffer || evbuffer_add(buffer.get(), body.data(), body.size()) != 0) {
        evhttp_send_error(request, HTTP_INTERNAL, nullptr);
        return;
    }
    // Publica o tipo do recurso e entrega o buffer de resposta ao Libevent
    evhttp_add_header(evhttp_request_get_output_headers(request), "Content-Type", type);
    evhttp_send_reply(request, HTTP_OK, nullptr, buffer.get());
}

/**
 * @brief Responde a uma requisição usando as rotas locais disponíveis
 * @param request Requisição HTTP entregue pelo Libevent
 * @param context Ponteiro para o ServerContext registrado com o callback
 */
void handleRequest(evhttp_request* request, void* context) {
    auto& server = *static_cast<ServerContext*>(context);
    const auto* uri = evhttp_request_get_evhttp_uri(request);
    const char* path = uri ? evhttp_uri_get_path(uri) : nullptr;

    // Usa um relógio monotônico para manter a velocidade independente da taxa de quadros
    using Clock = std::chrono::steady_clock;
    static const auto start = Clock::now();
    static PlayerJump jump; // O servidor local mantém uma partida compartilhada pelas requisições
    const std::chrono::duration<double> elapsed = Clock::now() - start;
    // Aceita POST para o comando e GET para a consulta de quadros e recursos
    const bool jumpRoute = path && std::string_view(path) == "/api/jump";
    const auto method = evhttp_request_get_command(request);
    if (method != (jumpRoute ? EVHTTP_REQ_POST : EVHTTP_REQ_GET)) {
        evhttp_add_header(evhttp_request_get_output_headers(request), "Allow", jumpRoute ? "POST" : "GET");
        evhttp_send_error(request, HTTP_BADMETHOD, nullptr);
        return;
    }
    // Registra o salto no relógio usado para atualizar os quadros
    if (jumpRoute) {
        jump.start(elapsed.count());
        evhttp_send_reply(request, 204, nullptr, nullptr);
        return;
    }

    // Atualiza a cena antes de converter o quadro em bytes RGBA
    if (path && std::string_view(path) == "/api/frame/all") {
        try {
            motion::updateGameScene(server.scene, elapsed.count(), jump);
            const auto frame = renderGameScene(server.scene);
            evhttp_add_header(evhttp_request_get_output_headers(request), "Cache-Control", "no-store");
            sendBody(request, "application/octet-stream", encodeFrame(frame));
        } catch (const std::exception& error) {
            std::cerr << error.what() << '\n';
            evhttp_send_error(request, HTTP_INTERNAL, nullptr);
        }
        return;
    }

    // Procura a página, os recursos do navegador ou as dimensões da cena
    for (const auto& route : server.routes) {
        if (path == nullptr || std::string_view(path) != route.path) {
            continue;
        }

        sendBody(request, route.contentType, route.body);
        return;
    }

    evhttp_send_error(request, HTTP_NOTFOUND, nullptr);
}

}

/**
 * @brief Prepara a página e atende às requisições em 127.0.0.1 na porta 8080
 * @param[in,out] scene Cena cujas instâncias são atualizadas nas requisições de quadro
 * @throws std::runtime_error Se a leitura da interface, a inicialização ou o laço do servidor falhar
 */
void runWebServer(GameScene& scene) {
    // Carrega os recursos fixos uma vez e informa ao Canvas as dimensões reais do framebuffer
    Routes routes{{
        {"/", "text/html; charset=utf-8", readAsset("web/index.html")},
        {"/style.css", "text/css; charset=utf-8", readAsset("web/style.css")},
        {"/viewer.js", "text/javascript; charset=utf-8", readAsset("web/viewer.js")},
        {"/api/scene", "application/json", "{\"width\":" + std::to_string(static_cast<int>(pipeline::viewportWidth))
            + ",\"height\":" + std::to_string(static_cast<int>(pipeline::viewportHeight)) + "}"},
    }};

    // Vincula o servidor à interface local e entra no laço de atendimento
    const std::unique_ptr<event_base, decltype(&event_base_free)> loop(event_base_new(), event_base_free);
    if (!loop) {
        throw std::runtime_error("Falha ao criar o laço de eventos");
    }
    const std::unique_ptr<evhttp, decltype(&evhttp_free)> server(evhttp_new(loop.get()), evhttp_free);
    if (!server || evhttp_bind_socket(server.get(), "127.0.0.1", 8080) != 0) {
        throw std::runtime_error("Falha ao iniciar o servidor em 127.0.0.1:8080");
    }
    // Registra o contexto que permanece válido enquanto o laço do servidor atende requisições
    evhttp_set_allowed_methods(server.get(), EVHTTP_REQ_GET | EVHTTP_REQ_POST);
    evhttp_set_timeout(server.get(), 10);
    ServerContext context{routes, scene};
    evhttp_set_gencb(server.get(), handleRequest, &context);
    std::cout << "Visualizador disponível em http://127.0.0.1:8080\n" << std::flush;
    if (event_base_dispatch(loop.get()) < 0) {
        throw std::runtime_error("Falha no servidor HTTP");
    }
}
