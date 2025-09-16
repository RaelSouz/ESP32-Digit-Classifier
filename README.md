# ESP32 Digit Classifier

Rede neural convolucional treinada em Python e implantada em C++ no **ESP32-2432S028** para reconhecimento de dígitos manuscritos em tempo real.  
Desenhe diretamente no display e veja a predição instantaneamente.

![Preview](/docs/preview.jpg)

![C++17](https://img.shields.io/badge/C++-17-blue)
[![LVGL](https://img.shields.io/badge/LVGL-9.2.0-brightgreen)](https://lvgl.io)
[![TFT_eSPI](https://img.shields.io/badge/TFT_eSPI-2.5.43-brightgreen)](https://github.com/Bodmer/TFT_eSPI)
[![TensorFlowLite](https://img.shields.io/badge/TensorFlowLite-1.0.0-brightgreen)](https://www.tensorflow.org/lite/microcontrollers)
[![XPT2046_Touchscreen](https://img.shields.io/badge/XPT2046_Touchscreen-1.4-brightgreen)](https://github.com/PaulStoffregen/XPT2046_Touchscreen)
![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)
![Arduino](https://img.shields.io/badge/Framework-Arduino-green)

---

## Hardware Utilizado
- **ESP32-2432S028** (ESP32 + Display TFT ILI9341 + Touch XPT2046 integrados)  
- **Computador** (usado apenas para treinamento do modelo em Python)

---

## Bibliotecas

### C++ (ESP32)

- [LVGL](https://lvgl.io/) – Interface gráfica  
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) – Driver do display  
- [XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen) – Driver do touch  
- [TensorFlow Lite for Microcontrollers](https://www.tensorflow.org/lite/microcontrollers) – Execução do modelo de IA no ESP32  

**Nota**: SquareLine Studio foi usado apenas para auxiliar na criação da UI, não é dependência do projeto.

### Python (Treinamento)

- [TensorFlow](https://www.tensorflow.org/) – Treinamento e teste do modelo  
- [Matplotlib](https://matplotlib.org/) – Visualização de gráficos.

---

## Funcionalidades
- Treinamento do modelo em Python com exportação para TFLite Micro (`.tflite`)
- Porte do modelo para C++ para execução no ESP32
- Interface gráfica com:  
  - Área para desenhar dígitos.  
  - Botões: "Limpar" e "Inferir"
  - Exibição do dígito reconhecido + confiança da predição
  - Gráfico com as probabilidades para as classes de 0 a 9

---

## Como Rodar o Projeto
**1. Clone o projeto**
``` bash
git clone https://github.com/RaelSouz/ESP32-Digit-Classifier.git
cd ESP32-Digit-Classifier
```
**2. (Opcional) Treine seu próprio modelo**
- Abra o notebook `training/train.ipynb` (Jupyter)
- Treine uma rede neural com o dataset desejado (por padrão: MNIST)
- Exporte o modelo para TensorFlow Lite Micro

> **Atenção**: Caso altere a arquitetura do modelo, será necessário ajustar o código C++ (tamanhos da arena, canvas, etc.)

**3. Compile e envie para o ESP32**
- Abra o projeto no **PlatformIO** e faça as alteraçoes caso seja necessário.
- Todas as bibliotecas serão gerenciadas automaticamente
- Compile o firmware e faça upload para o **ESP32-2432S028**

**4. Execute no dispositivo**
- Desenhe um dígito no display touchscreen
- O botão Test processa a imagem e exibe a predição em tempo real.
- Use o botão “Limpar” para apagar o canvas e desenhar novamente

---

## Testes e Exemplos
- O código de teste `test/sample_inference.cpp` realiza inferência com uma amostra do dataset MNIST.
- Essa amostra é gerada com o notebook `training/sample_gen.ipynb`
