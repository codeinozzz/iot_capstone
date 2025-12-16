
**Fecha de Creación**: Diciembre 2025  
**Estado**: Funcional - Probado en Wokwi
**Estudiante**: Santiago Osorio



# Proyecto IoT - Supervisión Medioambiental en Entorno Industrial

## Descripción del Proyecto

Sistema IoT completo para monitoreo y control de temperatura y humedad en un almacén inteligente de alimentos. El sistema genera alertas automáticas cuando la temperatura supera los 37°C y permite control remoto de ventilación.

---

## Objetivos

- Monitorear temperatura y humedad en tiempo real
- Generar alertas cuando temperatura > 37°C
- Activar ventilación automática o remota
- Visualizar datos históricos mediante dashboard
- Control remoto mediante aplicación Python

---

## Diagrama de Bloques - Arquitectura del Sistema

```
┌─────────────────────────────────────────────────────────────────┐
│                    CAPA 5: APLICACIÓN / USUARIO                 │
│                                                                   │
│  - Control App Python (Consola)                                  │
│  - Dashboard ThingSpeak (Visualización Web)                      │
│                                                                   │
└───────────────────────────────┬─────────────────────────────────┘
                                │
                                ↓
┌─────────────────────────────────────────────────────────────────┐
│              CAPA 4: PLATAFORMA IoT / SERVICIOS                 │
│                                                                   │
│  - ThingSpeak API (Almacenamiento y visualización)               │
│  - Broker MQTT (test.mosquitto.org)                              │
│                                                                   │
└───────────────────────────────┬─────────────────────────────────┘
                                │
                                ↓
┌─────────────────────────────────────────────────────────────────┐
│                  CAPA 3: RED / COMUNICACIÓN                     │
│                                                                   │
│  - WiFi (Wokwi-GUEST)                                            │
│  - Protocolo MQTT                                                │
│  - HTTP/HTTPS                                                    │
│                                                                   │
└───────────────────────────────┬─────────────────────────────────┘
                                │
                                ↓
┌─────────────────────────────────────────────────────────────────┐
│              CAPA 2: PROCESAMIENTO / CONTROLADOR                │
│                                                                   │
│  - ESP32 DevKit V1                                               │
│  - Código C++ (PlatformIO)                                       │
│  - Lógica de control y alertas                                   │
│                                                                   │
└───────────────────────────────┬─────────────────────────────────┘
                                │
                                ↓
┌─────────────────────────────────────────────────────────────────┐
│             CAPA 1: SENSORES Y ACTUADORES (HARDWARE)            │
│                                                                   │
│  SENSORES:               ACTUADORES:              CONTROLES:     │
│  - DHT22                 - Servo Motor            - Botón 1 (ON) │
│    (Temp/Humedad)        - Buzzer                 - Botón 2 (OFF)│
│                          - LED Rojo                               │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘
```

---

## Flujo de Datos

```
1. DHT22 ──► ESP32 ──► Lectura Temp/Humedad cada 2 segundos

2. ESP32 ──► MQTT Broker ──► Publicación en topics:
                             - almacen/temperatura
                             - almacen/humedad
                             - almacen/alerta

3. ESP32 ──► ThingSpeak API ──► Envío cada 15 segundos
                                 - Field1: Temperatura
                                 - Field2: Humedad

4. Control App ──► MQTT Broker ──► ESP32 ──► Servo Motor
   (Comandos: ON/OFF)

5. ThingSpeak ──► Dashboard Web ──► Visualización gráfica
```

---

## Componentes Hardware

| Componente | Descripción | Pin ESP32 |
|------------|-------------|-----------|
| **DHT22** | Sensor temperatura/humedad | D15 |
| **Servo Motor** | Actuador ventilación | D14 |
| **Buzzer** | Alarma sonora | D13 |
| **LED Rojo** | Indicador visual | D12 |
| **Botón 1** | Control manual ON | D25 |
| **Botón 2** | Control manual OFF | D26 |
| **Resistor** | 220Ω para LED | - |

---

## Requisitos Funcionales

1. **Monitoreo Continuo**
   - Lectura de temperatura y humedad cada 2 segundos
   - Publicación MQTT en tiempo real
   - Envío a ThingSpeak cada 15 segundos

2. **Sistema de Alertas**
   - Detección automática cuando temperatura > 37°C
   - Activación de LED rojo
   - Beep continuo del buzzer
   - Mensaje MQTT de alerta

3. **Control de Ventilación**
   - Activación automática del servo cuando T > 37°C
   - Control remoto via aplicación Python
   - Control manual mediante botones físicos
   - Tres modos: Automático / Remoto / Manual

4. **Visualización**
   - Dashboard ThingSpeak con gráficos históricos
   - Indicadores de umbral (línea roja en 37°C)
   - Registro de eventos y alertas

5. **Comunicación**
   - Conexión WiFi
   - Protocolo MQTT para IoT
   - API REST para ThingSpeak

---

## Requisitos No Funcionales

### Hardware Requerido
- Controlador: ESP32 DevKit V1
- Sensor: DHT22
- Actuadores: Servo Motor, Buzzer
- Indicadores: LED Rojo
- Controles: 2 Botones (Push Button)
- Electrónica: Resistor 220Ω

### Software y Plataformas
- Framework: Arduino (PlatformIO)
- Librerías: DHT sensor, PubSubClient, ESP32Servo
- Broker MQTT: test.mosquitto.org (puerto 1883)
- Plataforma IoT: ThingSpeak
- Simulador: Wokwi
- Control App: Python 3 con paho-mqtt

---

## Estrategia de Ciberseguridad

### Implementadas:
1. **Conexión WiFi** con credenciales configurables
2. **Broker MQTT público** para desarrollo/demostración
3. **Topics MQTT específicos** para cada función
4. **Validación de mensajes** en callback MQTT
5. **Control de acceso** mediante topics separados

#
---

## Aplicación de Control Remoto

### Características:
- Interfaz de consola interactiva
- Visualización estado del sistema en tiempo real
- Comandos para activar/desactivar ventilación
- Recepción de alertas automáticas
- Feedback visual de comandos enviados

### Uso:
```bash
python3 control_app.py
```

### Menú Principal:
```
1. Ver estado del sistema
2. Activar ventilación (Servo ON)
3. Desactivar ventilación (Servo OFF)
4. Salir
```

---

## Topics MQTT Utilizados

| Topic | Tipo | Descripción |
|-------|------|-------------|
| `almacen/temperatura` | Publicar | Lectura de temperatura |
| `almacen/humedad` | Publicar | Lectura de humedad |
| `almacen/alerta` | Publicar | Mensajes de alerta |
| `almacen/servo` | Suscribir | Control remoto (ON/OFF) |
| `almacen/respuesta` | Publicar | Confirmación comandos |
| `almacen/servo/estado` | Publicar | Estado control manual |

---

## Dashboard ThingSpeak

### Campos Configurados:
- **Field 1**: Temperatura (°C)
- **Field 2**: Humedad (%)

### Visualizaciones:
- Gráfico de línea temporal para temperatura
- Gráfico de línea temporal para humedad
- Indicadores numéricos actuales
- Línea de umbral en 37°C (roja)

---

## Pruebas y Validación

### Casos de Prueba:

1. **Temperatura Normal (< 37°C)**
   - LED apagado
   - Buzzer silencioso
   - Servo en posición 0°
   - Publicación normal a MQTT/ThingSpeak

2. **Temperatura Alta (> 37°C)**
   - LED encendido
   - Buzzer sonando
   - Servo activado a 90°
   - Alerta MQTT publicada

3. **Control Remoto**
   - Comando ON recibido y ejecutado
   - Comando OFF recibido y ejecutado
   - Confirmación enviada

4. **Control Manual**
   - Botón 1 activa servo
   - Botón 2 desactiva servo
   - Anula control automático/remoto

---

## Estructura del Proyecto

```
Capstone_proyect_food_warehouse/
├── diagram.json              # Configuración Wokwi
├── platformio.ini           # Configuración PlatformIO
├── wokwi.toml              # Configuración simulador
└── src/
    └── main_thingspeak.cpp # Código principal ESP32

controler/
├── control_app.py          # Aplicación control Python
└── requirements.txt        # Dependencias Python
```

---

## Notas Adicionales

### Configuración ThingSpeak API:
- API Key: Configurar en variable `apiKey` del código
- Intervalo de actualización: 15 segundos (límite gratuito)

### Broker MQTT:
- Servidor: test.mosquitto.org
- Puerto: 1883 (sin TLS)
- No requiere autenticación

### Simulación Wokwi:
- Temperatura inicial DHT22: 38°C (para pruebas de alerta)

---

