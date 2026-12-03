# Define en tiempo de compilacion las variables opcionales del .env.
#
# Las obligatorias (COUNTRY, MQTT_SERVER, ...) las lee platformio.ini con
# ${sysenv.VARIABLE}. Las opcionales no pueden ir ahi: si la variable falta,
# ${sysenv.VARIABLE} se expande a vacio y "-D I2C_SDA=" no compila. Aqui se
# definen solo si existen, y si no, valen los #ifndef de las cabeceras.
import os

Import("env")

OPCIONALES = {
    "I2C_SDA": "numero",    # pin SDA del bus I2C
    "I2C_SCL": "numero",    # pin SCL del bus I2C
    "OTA_MODEL": "texto",   # modelo de placa en el canal flota/<modelo>/ota
}

for nombre, tipo in OPCIONALES.items():
    valor = os.environ.get(nombre, "").strip()
    if not valor:
        continue
    if tipo == "numero":
        try:
            int(valor)
        except ValueError:
            print(f"[add_env_defines] {nombre}='{valor}' no es un numero; se ignora")
            continue
        env.Append(CPPDEFINES=[(nombre, valor)])
    else:
        env.Append(CPPDEFINES=[(nombre, env.StringifyMacro(valor))])
    print(f"[add_env_defines] {nombre}={valor}")

# ROOT_CA no puede viajar como "-D": un certificado tiene saltos de linea y el
# escapado de los defines no los soporta. Antes se descartaba, y ese descarte
# era silencioso: quien configuraba el secret veia la compilacion en verde y se
# quedaba con el certificado de Let's Encrypt que trae secrets.cpp. Si su broker
# usaba otra autoridad, el fallo aparecia mucho despues, en la placa, como un
# error de TLS sin relacion aparente.
#
# Ahora se escribe en una cabecera generada, como literal de cadena en crudo,
# que es la forma de meter saltos de linea en C++ sin escaparlos. Tiene que ser
# una variable y no otro "#define": el preprocesador termina cada directiva en
# el primer salto de linea, de modo que un literal en crudo dentro de un
# "#define" queda sin cerrar. La marca ROOT_CA_DESDE_ENTORNO le dice a
# secrets.cpp que incluya la cabecera.
# La clave publica con la que el dispositivo comprueba la firma del binario.
# Tiene el mismo problema que ROOT_CA y se resuelve igual: es un PEM con saltos
# de linea, de modo que no cabe en un "-D". Si no se define, vale la que trae
# libfirma.cpp, que es la del par de claves de esta serie.
#
# La clave publica no es un secreto: sirve para comprobar firmas, no para
# hacerlas. Se puede dejar en el repositorio a la vista. La privada es la que
# vive en un secret y no sale del flujo de trabajo.
clave = os.environ.get("OTA_PUBLIC_KEY", "").strip().strip('"')
if not clave:
    print("[add_env_defines] OTA_PUBLIC_KEY sin definir; se usa la de libfirma.cpp")
elif "BEGIN PUBLIC KEY" not in clave:
    print("[add_env_defines] OTA_PUBLIC_KEY no parece una clave publica PEM; se ignora")
else:
    pem_clave = clave.replace("\\n", "\n").strip()
    destino_clave = os.path.join(env.subst("$PROJECT_INCLUDE_DIR"), "clave_ota_env.h")
    with open(destino_clave, "w", encoding="utf-8") as f:
        f.write("// Generado por scripts/add_env_defines.py en cada compilacion.\n")
        f.write("// No editarlo y no versionarlo.\n")
        f.write("#pragma once\n")
        f.write('static const char CLAVE_OTA_ENV[] = R"PEM(' + pem_clave + '\n)PEM";\n')
    env.Append(CPPDEFINES=["CLAVE_OTA_DESDE_ENTORNO"])
    print("[add_env_defines] OTA_PUBLIC_KEY tomada del entorno")

ca = os.environ.get("ROOT_CA", "").strip().strip('"')
if not ca:
    print("[add_env_defines] ROOT_CA sin definir; se usa el de secrets.cpp")
elif "BEGIN CERTIFICATE" not in ca:
    print("[add_env_defines] ROOT_CA no parece un certificado PEM; se ignora")
else:
    # El .env y los secrets guardan el PEM en una sola linea con "\n" literales.
    # Un PEM con saltos de verdad tambien vale: esto no lo estropea.
    pem = ca.replace("\\n", "\n").strip()
    destino = os.path.join(env.subst("$PROJECT_INCLUDE_DIR"), "root_ca_env.h")
    with open(destino, "w", encoding="utf-8") as f:
        f.write("// Generado por scripts/add_env_defines.py en cada compilacion.\n")
        f.write("// No editarlo y no versionarlo.\n")
        f.write("#pragma once\n")
        f.write('static const char ROOT_CA_ENV[] = R"PEM(' + pem + '\n)PEM";\n')
    env.Append(CPPDEFINES=["ROOT_CA_DESDE_ENTORNO"])
    certificados = pem.count("BEGIN CERTIFICATE")
    print(f"[add_env_defines] ROOT_CA tomado del entorno "
          f"({certificados} certificado{'s' if certificados != 1 else ''})")
