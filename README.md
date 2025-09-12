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
- **Computador** (para treino do modelo em Python)

---

## Bibliotecas

### C++:

- [LVGL](https://lvgl.io/) – Interface gráfica  
- [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) – Driver do display  
- [XPT2046_Touchscreen](https://github.com/PaulStoffregen/XPT2046_Touchscreen) – Driver do touch  
- [TensorFlow Lite for Microcontrollers](https://www.tensorflow.org/lite/microcontrollers) – Execução do modelo de IA no ESP32  

**Nota**: SquareLine Studio foi usado apenas para auxiliar na criação da UI, não é dependência do projeto.

### Python

- [TensorFlow](https://www.tensorflow.org/) – Treinamento e teste do modelo  
- [Matplotlib](https://matplotlib.org/) – Visualização de gráficos.

---

## Funcionalidades
- Treinamento do modelo em Python com exportação para TFLite Micro.  
- Porte do modelo para C++ para rodar no ESP32.  
- Interface gráfica com:  
  - Área para desenhar dígitos.  
  - Botões para limpar o canvas e rodar a inferência.  
  - Label mostrando o dígito reconhecido e a confiança da predição.  
  - Gráfico exibindo as probabilidades para cada dígito (0–9).  

---

## Status do Projeto
- O modelo treinado em Python atinge **98%–99% de acurácia** no dataset de teste do **MNIST**.  
- Durante a execução no **ESP32-2432S028**, a precisão varia entre **95% e 99%**, dependendo do dígito desenhado e da qualidade da entrada.  
- O sistema está totalmente funcional, com UI integrada e inferência em tempo real.  

Próximos passos:  
- Ajustar o modelo para aumentar a robustez da predição.  
- Melhorar a experiência de desenho no canvas, tornando mais fluida e precisa a captura do dígito.  

---

## Como Rodar
1. Treine e exporte o modelo em Python utilizando o **Notebook Jupyter** disponível em `training/train.ipynb`.  
2. Configure, compile e faça o upload do código para o **ESP32-2432S028** via **PlatformIO**.  
3. Após o upload, desenhe um dígito no display e visualize a predição em tempo real.  

**Nota**: O código de teste `test/sample_inference.cpp` usa um sample do dataset mnist gerado com `training/sample_gen.ipynb` para inferencia.