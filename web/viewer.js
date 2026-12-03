// Obtém o Canvas de destino e o elemento que informa falhas de conexão
const canvas = document.querySelector("#viewport");
const status = document.querySelector("#status");
const context = canvas.getContext("2d");

/**
 * @brief Envia um comando de salto ao pressionar a barra de espaço
 * @param event Evento de teclado que identifica a tecla e a repetição automática
 * @return Promessa concluída após tratar o evento e a resposta do servidor
 */
window.addEventListener("keydown", async (event) => {
  // Espaço dispara um único comando por pressão e evita a rolagem da página
  if (event.code !== "Space") return;
  event.preventDefault();
  if (event.repeat) return;
  try {
    const response = await fetch("/api/jump", {method: "POST"});
    if (!response.ok) throw new Error("Falha ao solicitar salto");
  } catch (error) {
    status.hidden = false;
    status.textContent = "Falha ao enviar o salto.";
    console.error(error);
  }
});

/**
 * @brief Exibe o quadro RGBA recebido do backend e agenda a próxima atualização
 * @return Promessa concluída após exibir o quadro ou agendar uma nova tentativa
 */
async function drawFrame() {
  try {
    const response = await fetch("/api/frame/all", {cache: "no-store"});
    if (!response.ok) throw new Error("Falha ao receber o quadro");

    // Interpreta quatro bytes por pixel na mesma ordem RGBA enviada pelo servidor
    const pixels = new Uint8ClampedArray(await response.arrayBuffer());
    context.putImageData(new ImageData(pixels, canvas.width, canvas.height), 0, 0);
    status.hidden = true;

    // Busca o próximo quadro depois de apresentar o atual
    requestAnimationFrame(drawFrame);
  } catch (error) {
    status.hidden = false;
    status.textContent = "Aguardando o servidor…";
    console.error(error);
    setTimeout(drawFrame, 1000);
  }
}

/**
 * @brief Ajusta o Canvas às dimensões da cena e inicia a apresentação dos quadros
 * @return Promessa concluída após preparar o Canvas ou comunicar a falha de carregamento
 */
async function startScene() {
  try {
    const metadata = await fetch("/api/scene");
    if (!metadata.ok) throw new Error("Falha ao receber a cena");

    // Ajusta a resolução interna do Canvas antes do primeiro quadro
    const {width, height} = await metadata.json();
    canvas.width = width;
    canvas.height = height;
    requestAnimationFrame(drawFrame);
  } catch (error) {
    status.textContent = "Falha ao carregar a cena.";
    console.error(error);
  }
}

startScene();
