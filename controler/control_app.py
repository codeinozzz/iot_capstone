#!/usr/bin/env python3
"""
========================================
APLICACIÓN DE CONTROL REMOTO
Sistema IoT - Almacén de Alimentos
========================================
Control del servo motor via MQTT
"""

import paho.mqtt.client as mqtt
import time
import sys

# Configuración MQTT
MQTT_BROKER = "test.mosquitto.org"
MQTT_PORT = 1883
TOPIC_SERVO = "almacen/servo"
TOPIC_TEMP = "almacen/temperatura"
TOPIC_HUM = "almacen/humedad"
TOPIC_ALERT = "almacen/alerta"
TOPIC_RESPUESTA = "almacen/respuesta"
TOPIC_SERVO_ESTADO = "almacen/servo/estado"

# Variables globales
ultima_temperatura = "N/A"
ultima_humedad = "N/A"
ultima_alerta = "Sin alertas"
cliente_conectado = False

# Callback cuando se conecta al broker
def on_connect(client, userdata, flags, rc):
    global cliente_conectado
    if rc == 0:
        cliente_conectado = True
        print("✓ Conectado al broker MQTT")
        print(f"  Broker: {MQTT_BROKER}")
        print(f"  Puerto: {MQTT_PORT}")
        # Suscribirse a topics de lectura
        client.subscribe(TOPIC_TEMP)
        client.subscribe(TOPIC_HUM)
        client.subscribe(TOPIC_ALERT)
        client.subscribe(TOPIC_RESPUESTA)
        client.subscribe(TOPIC_SERVO_ESTADO)
        print("✓ Suscrito a topics de monitoreo y control")
    else:
        cliente_conectado = False
        print(f"✗ Error de conexión. Código: {rc}")

# Callback cuando se desconecta
def on_disconnect(client, userdata, rc):
    global cliente_conectado
    cliente_conectado = False
    if rc != 0:
        print(f"⚠️  Desconexión inesperada. Código: {rc}")

# Callback cuando llega un mensaje
def on_message(client, userdata, msg):
    global ultima_temperatura, ultima_humedad, ultima_alerta

    topic = msg.topic
    payload = msg.payload.decode()

    if topic == TOPIC_TEMP:
        ultima_temperatura = payload
    elif topic == TOPIC_HUM:
        ultima_humedad = payload
    elif topic == TOPIC_ALERT:
        ultima_alerta = payload
        print(f"\nALERTA RECIBIDA: {payload}")
        mostrar_menu()
    elif topic == TOPIC_RESPUESTA:
        print(f"\nRESPUESTA DEL ESP32: {payload}")
    elif topic == TOPIC_SERVO_ESTADO:
        print(f"\nESTADO DEL SERVO: {payload}")

def mostrar_estado():
    """Muestra el estado actual del sistema"""
    print("\n" + "="*50)
    print("ESTADO ACTUAL DEL SISTEMA")
    print("="*50)
    print(f"Temperatura: {ultima_temperatura}°C")
    print(f"umedad:     {ultima_humedad}%")
    print(f"Alerta:      {ultima_alerta}")
    print("="*50)

def activar_servo(client):
    """Activa el servo (ventilación ON)"""
    global cliente_conectado

    if not cliente_conectado:
        print("\n✗ Error: No hay conexión con el broker MQTT")
        print("  Espera a que se restablezca la conexión")
        return

    print("\nActivando servo motor...")
    print("  Enviando comando al ESP32...")

    # Publicar con QoS=1 para garantizar entrega
    result = client.publish(TOPIC_SERVO, "ON", qos=1)

    # Esperar a que se publique
    result.wait_for_publish()

    if result.is_published():
        print("✓ Comando enviado exitosamente")
        print("  Topic: almacen/servo")
        print("  Payload: ON")
        print("  Esperando respuesta del ESP32...")
        time.sleep(0.5)  # Dar tiempo para recibir respuesta
    else:
        print("✗ Error al enviar comando")
        print(f"  Código de retorno: {result.rc}")

def desactivar_servo(client):
    """Desactiva el servo (ventilación OFF)"""
    global cliente_conectado

    if not cliente_conectado:
        print("\n✗ Error: No hay conexión con el broker MQTT")
        print("  Espera a que se restablezca la conexión")
        return

    print("\nDesactivando servo motor...")
    print("  Enviando comando al ESP32...")

    # Publicar con QoS=1 para garantizar entrega
    result = client.publish(TOPIC_SERVO, "OFF", qos=1)

    # Esperar a que se publique
    result.wait_for_publish()

    if result.is_published():
        print("✓ Comando enviado exitosamente")
        print("  Topic: almacen/servo")
        print("  Payload: OFF")
        print("  Esperando respuesta del ESP32...")
        time.sleep(0.5)  # Dar tiempo para recibir respuesta
    else:
        print("✗ Error al enviar comando")
        print(f"  Código de retorno: {result.rc}")

def mostrar_menu():
    """Muestra el menú de opciones"""
    global cliente_conectado
    estado_conexion = "✓ Conectado" if cliente_conectado else "✗ Desconectado"

    print("\n" + "="*50)
    print("🎮 MENÚ DE CONTROL")
    print("="*50)
    print(f"Estado MQTT: {estado_conexion}")
    print("-" * 50)
    print("1. Ver estado del sistema")
    print("2. Activar ventilación (Servo ON)")
    print("3. Desactivar ventilación (Servo OFF)")
    print("4. Salir")
    print("="*50)

def main():
    """Función principal"""
    print("\n" + "="*50)
    print("SISTEMA DE CONTROL REMOTO")
    print("   Almacén Inteligente de Alimentos")
    print("="*50)
    
    # Crear cliente MQTT
    client = mqtt.Client("ControlApp-Python")
    client.on_connect = on_connect
    client.on_disconnect = on_disconnect
    client.on_message = on_message
    
    # Conectar al broker
    print(f"\n🔌 Conectando a broker MQTT...")
    try:
        client.connect(MQTT_BROKER, MQTT_PORT, 60)
    except Exception as e:
        print(f"✗ Error: No se pudo conectar al broker")
        print(f"  {e}")
        sys.exit(1)
    
    # Iniciar loop en segundo plano
    client.loop_start()
    
    # Esperar conexión
    time.sleep(2)
    
    # Menú principal
    while True:
        mostrar_menu()
        
        try:
            opcion = input("\nSelecciona una opción (1-4): ").strip()
            
            if opcion == "1":
                mostrar_estado()
                
            elif opcion == "2":
                activar_servo(client)
                
            elif opcion == "3":
                desactivar_servo(client)
                
            elif opcion == "4":
                print("\nCerrando aplicación...")
                client.loop_stop()
                client.disconnect()
                print("✓ Desconectado del broker")
                print("¡Hasta luego!")
                break
                
            else:
                print("\n✗ Opción inválida. Intenta de nuevo.")
                
        except KeyboardInterrupt:
            print("\n\nCerrando aplicación...")
            client.loop_stop()
            client.disconnect()
            print("✓ Desconectado del broker")
            break
        except Exception as e:
            print(f"\n✗ Error: {e}")

if __name__ == "__main__":
    main()