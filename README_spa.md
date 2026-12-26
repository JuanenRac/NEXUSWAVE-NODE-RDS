<!-- =============================================================================
NEXUSWAVE-NODE-RDS
Copyright (C) JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
GPL-3.0-or-later - see LICENSE
============================================================================= -->

<p align="center">
  <img src="images/NEXUSWAVE_BANNER.svg" alt="NEXUSWAVE-NODE-RDS banner" width="100%">
</p>

# NEXUSWAVE-NODE-RDS

<p align="center">
  <a href="README.md">English</a> |
  <b>Español</b> |
  <a href="README_deu.md">Deutsch</a> |
  <a href="README_fra.md">Français</a> |
  <a href="README_ita.md">Italiano</a> |
  <a href="README_jpn.md">日本語</a> |
  <a href="README_zho.md">简体中文</a> |
  <a href="README_por.md">Português</a>
</p>

### Nodo de generación RDS

<p align="center">
  <img src="https://img.shields.io/badge/License-GPL--3.0--or--later-0284c7.svg" alt="License">
  <img src="https://img.shields.io/badge/Version-0.0.8-1d4ed8.svg" alt="Version">
  <img src="https://img.shields.io/badge/Maturity-scaffolding-94a3b8.svg" alt="Maturity">
</p>

---

**Dónde está:** versión 0.0.8. Por ahora hay unas primeras piezas que funcionan, probadas solo con pruebas automáticas en un PC; el resto de las funciones de abajo están previstas. Nada se ha probado en hardware real.

| | |
|---|---|
| Pruebas | 16 (`ctest`, `unittest`) |

## Resumen

NEXUSWAVE es una plataforma modular de nodos, subsistemas y herramientas para generar, procesar, distribuir, supervisar y controlar radiodifusión FM analógica. Trabaja con MPX en banda base; no genera ni amplifica RF.

Generación RDS como equipo propio o como subsistema de otro nodo, con perfiles de datos básico, avanzado y completo sobre un único motor que vive en AUDIO-DSP. La plataforma no está elegida. Hoy tiene, probado solo con pruebas en el PC: los tres perfiles de datos y el motor RDS de AUDIO-DSP como copia bloqueada (grupos 0A, 2A, 4A, 14A y 14B, un planificador y unos ajustes con validación estricta en un formato de texto que edita NEXUSWAVE-STUDIO). El mismo motor alimenta el modulador de AUDIO-DSP, probado allí en simulación; este nodo aún no genera la subportadora y ningún receptor de radio la ha decodificado. Los ajustes también pueden llegar del servidor como la orden rds.apply, probada en un nodo simulado; el firmware que la recibe por MQTT nunca ha funcionado en una placa. Para la placa Waveshare ESP32-P4-ETH su firmware tiene además la red, los ajustes por el puerto serie y las actualizaciones firmadas (desde un paquete o desde GitHub, las dos apagadas por defecto); no se ha ejecutado en la placa. Admite además una lista de nombres de emisora, y su panel web enseña los ajustes RDS que tiene el nodo. El panel enseña además la lista de nombres de emisora recibida y el RadioText. El nodo tiene además las entradas UECP, de lo que está sonando y del horario, apagadas por defecto, y su panel web dice cuáles están encendidas; la subportadora sigue sin generarse en el chip. Probado en bucle local en un PC, no en una placa. El panel web del nodo agrupa los ajustes por áreas (nodo y red, panel y actualizaciones y, donde el nodo los tiene, audio en la red y potencia del transmisor), con nombres en ocho idiomas y una lista para todo lo que se activa o desactiva; probado en un PC, no en una placa. El panel activa además el horario, las entradas de tema en emisión y UECP, las marcas de tráfico, la hora y la rotación del nombre de la emisora, y edita el nombre y el RadioText. Sus ajustes RDS admiten además mensajes de tráfico (TMC) y avisos de emergencia (EWS), ambos apagados de fábrica; el panel web los activa y solo inicia o termina un aviso tras una confirmación, y un reinicio nunca recupera un aviso. Probado solo en un PC, sin receptor. También puede tomar el RadioText de una fuente de la red local (una dirección HTTP, los metadatos de una emisión o un servidor TCP), con filtros y una plantilla, que se ajusta por el puerto serie y está apagada por defecto; y simula las portadoras adicionales de RDS2 en 66,5, 71,25 y 76 kHz, sin nada en el aire. Probado solo con pruebas en un PC, ni en una placa ni con un receptor.

## Estado del proyecto

🟢 Hecho y verificado · 🟡 Funciona, con límites conocidos · 🟠 Hecho en parte o sin verificar · 🔴 Sin hacer

| Área | Estado | Qué significa aquí |
|---|---|---|
| Software | 🟠 | Escrito en parte: existen las primeras piezas; el resto de las funciones previstas no está escrito. |
| Pruebas | 🟠 | Pruebas automáticas en un PC con datos inventados; sin equipos reales. |
| Hardware | 🔴 | Nada ha funcionado en hardware real. |
| Documentación | 🟠 | Ocho README y primeras notas; crecerá con el código. |

## Alcance previsto

- Perfiles de datos básico, avanzado y completo
- Datos del programa recibidos del servidor
- Sigue funcionando sin el servidor

## Arquitectura

<p align="center">
  <img src="images/architecture.svg" alt="NEXUSWAVE-NODE-RDS - Arquitectura" width="100%">
</p>

Partes principales: Data profiles, Group scheduler.

## Estructura del repositorio

<p align="center">
  <img src="images/repository-structure.svg" alt="NEXUSWAVE-NODE-RDS - Estructura del repositorio" width="100%">
</p>

## Primeros pasos

Clona el repositorio y ejecuta la comprobación y las pruebas (Python 3.11 o superior; el resto de herramientas depende del lenguaje del repositorio):

```bash
git clone https://github.com/JuanenRac/NEXUSWAVE-NODE-RDS.git
cd NEXUSWAVE-NODE-RDS
python tools/nexuswave_ci_validate.py
python tools/nexuswave_project_tool.py build-test .
```

## Reglas básicas

- Nada de aquí está validado en hardware real; los resultados proceden de documentos, pruebas o simuladores.
- Las protecciones críticas son físicas o de un controlador independiente; ningún rol ni comando las anula y cada nodo conserva autonomía local.
- En el banco, usa carga ficticia o ninguna etapa de RF y cumple la ley de tu país.

## Repositorios relacionados

**NEXUSWAVE** está formado por repositorios independientes. Cada uno tiene su versión, sus pruebas y su README; esta es la familia completa:

* **[NEXUSWAVE-DOCS](https://github.com/JuanenRac/NEXUSWAVE-DOCS)** - Documentación, marca y generador de README de NEXUSWAVE
* **[NEXUSWAVE-CORE](https://github.com/JuanenRac/NEXUSWAVE-CORE)** - Contratos, modelos y esquemas compartidos de NEXUSWAVE
* **[NEXUSWAVE-API](https://github.com/JuanenRac/NEXUSWAVE-API)** - Contrato HTTP, WebSocket y MQTT versionado de NEXUSWAVE
* **[NEXUSWAVE-SDK](https://github.com/JuanenRac/NEXUSWAVE-SDK)** - Librerías cliente del API de NEXUSWAVE
* **[NEXUSWAVE-TEST](https://github.com/JuanenRac/NEXUSWAVE-TEST)** - Simuladores, vectores de conformidad y bancos de NEXUSWAVE
* **[NEXUSWAVE-AUDIO-DSP](https://github.com/JuanenRac/NEXUSWAVE-AUDIO-DSP)** - Algoritmos DSP reutilizables y motores MPX y RDS
* **[NEXUSWAVE-FIRMWARE](https://github.com/JuanenRac/NEXUSWAVE-FIRMWARE)** - Software embebido común de los nodos NEXUSWAVE
* **[NEXUSWAVE-NODE-IP-MPX](https://github.com/JuanenRac/NEXUSWAVE-NODE-IP-MPX)** - Audio IP a MPX estéreo y RDS
* **NEXUSWAVE-NODE-RDS** (este repositorio) - Nodo de generación RDS
* **[NEXUSWAVE-NODE-AUDIO-PROCESSOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-AUDIO-PROCESSOR)** - Nodo de procesado de audio y redundancia de fuentes
* **[NEXUSWAVE-NODE-MONITOR](https://github.com/JuanenRac/NEXUSWAVE-NODE-MONITOR)** - Monitor y analizador de audio, MPX y RDS
* **[NEXUSWAVE-NODE-TRANSMITTER-CONTROL](https://github.com/JuanenRac/NEXUSWAVE-NODE-TRANSMITTER-CONTROL)** - Telemetría, alarmas y control autorizado de transmisores
* **[NEXUSWAVE-SERVER](https://github.com/JuanenRac/NEXUSWAVE-SERVER)** - Servidor del API de NEXUSWAVE
* **[NEXUSWAVE-NETWORK](https://github.com/JuanenRac/NEXUSWAVE-NETWORK)** - Transporte, descubrimiento y comunicación segura
* **[NEXUSWAVE-MONITORING](https://github.com/JuanenRac/NEXUSWAVE-MONITORING)** - Servicio de telemetría y alarmas del servidor
* **[NEXUSWAVE-UI](https://github.com/JuanenRac/NEXUSWAVE-UI)** - Componentes web compartidos y reglas de diseño
* **[NEXUSWAVE-STUDIO](https://github.com/JuanenRac/NEXUSWAVE-STUDIO)** - Consola web de NEXUSWAVE
* **[NEXUSWAVE-HMI-LOCAL](https://github.com/JuanenRac/NEXUSWAVE-HMI-LOCAL)** - Pantalla táctil local de operación
* **[NEXUSWAVE-HARDWARE](https://github.com/JuanenRac/NEXUSWAVE-HARDWARE)** - Electrónica, mecánica y cadena MPX analógica
* **[NEXUSWAVE-TOOLS](https://github.com/JuanenRac/NEXUSWAVE-TOOLS)** - Utilidades de prueba, diagnóstico y mantenimiento
* **[NEXUSWAVE-UPDATER](https://github.com/JuanenRac/NEXUSWAVE-UPDATER)** - Instala y actualiza NEXUSWAVE en un ordenador
* **[NEXUSWAVE-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-ANDROID)** - Operación remota y supervisión en Android
* **[NEXUSWAVE-IOS](https://github.com/JuanenRac/NEXUSWAVE-IOS)** - Operación remota y supervisión en iPhone
* **[NEXUSWAVE-WATCH-ANDROID](https://github.com/JuanenRac/NEXUSWAVE-WATCH-ANDROID)** - Estado y alarmas en un reloj Wear OS

## 👤 Autor

**JuanenRac (Electro Hobby 3D)** · electrohobby3d@gmail.com

## Licencia

GPL-3.0-or-later. Ver [LICENSE](LICENSE). Revisa las licencias del código de terceros antes de reutilizarlo.
