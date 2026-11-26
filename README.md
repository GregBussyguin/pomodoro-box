# Pomodoro box: temporizador físico embarcado

Dispositivo dedicado para gerenciamento de tempo pelo método Pomodoro. O circuito utiliza microcontrolador AVR, display gráfico OLED SSD1306, alertas sonoros por buzzer piezoelétrico e gabinete impresso em 3D.

---

## Estrutura do repositório

```text
pomodoro-box/
├── cad/                        # Modelos 3D para impressão (FDM)
│   ├── caixinha bela2.stl      # Gabinete principal
│   └── tampa caixinha.stl      # Tampa de encaixe
├── firmware/                   # Código-fonte para Arduino
│   └── pomodoro_box.ino        # Máquina de estados, temporização e driver do display
├── docs/                       # Fotos e esquemáticos da montagem
├── .gitignore
└── README.md
```

---

## Componentes

* Microcontrolador: AVR (compatível com Arduino Nano, Uno ou Pro Mini)
* Interface visual: display OLED SSD1306 via I2C (128x64)
* Alertas sonoros: buzzer piezoelétrico acionado por modulação por largura de pulso (PWM)
* Gabinete: modelo modelado em CAD e impresso em PLA
