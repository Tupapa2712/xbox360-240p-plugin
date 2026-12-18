======================================================================
 T240Combo - script para Aurora
 Elige, detecta o crea la combinacion de botones de t240.xex desde la Xbox
======================================================================

QUE HACE
--------
Permite elegir, desde Aurora, la combinacion de botones que activa y
desactiva t240.xex en juegos nativos de Xbox 360 / XBLA (2560x240 <-> 480i).
Puedes usar una de las combinaciones de serie, DETECTARLA PULSANDO LOS
BOTONES EN EL MANDO, o crear una a medida escribiendola con el teclado
de la consola (para mandos, arcade sticks, adaptadores, etc.).
Guarda la eleccion en Hdd1:\t240.ini. El plugin relee ese fichero cada
5 segundos, asi que el cambio se aplica solo.

El idioma del script esta en INGLES por defecto y se puede cambiar desde
el propio menu (16 idiomas). La eleccion se guarda en Hdd1:\t240_combo.ini.

COMO SE INSTALA
---------------
1. Copia la carpeta T240Combo a:
       Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo\ (si Aurora esta en Hdd1:\AuroraLaunch) o Hdd1:\Aurora\Scripts\T240Combo\
   (algunas versiones de Aurora usan Hdd1:\Aurora\User\Scripts\Utility\; vale cualquiera de las dos)
2. En Aurora pulsa Back y abre Scripts.
3. Ejecuta "t240.xex - Button combo" (o "t240.xex - Combinacion..." si ya
   esta en espanol).

El instalador de PC ya la copia sola si marcas la casilla
"Script combinacion (Aurora)".

COMO USARLO
-----------
Al abrirlo veras en el titulo la combinacion actual y cuatro opciones:

- "Choose from list" / "Elegir de la lista": muestra las 8 combinaciones
  de serie en una lista; elige la que quieras y se guarda al momento.

- "Detect from controller" / "Detectar desde el mando": (requiere t240.xex
  v3.2, el de esta version; versiones anteriores siguen valiendo para las
  otras opciones). Pulsa A y luego mantén pulsados los botones que quieras
  durante 1 segundo. El plugin los detecta y los guarda solo, sin escribir
  nada:
      - Pulsar A (brevemente) para cerrar el aviso.
      - Mantén a la vez todos los botones de tu combinacion durante 1
        segundo (por ejemplo START+BACK, o los botones de tu arcade stick).
      - Al soltarlos, la combinacion se guarda en Hdd1:\t240.ini.
  Si t240.xex v3.2 no esta activo, el script te lo avisa; si no se detecta
  ningun boton, te avisa y puedes volver a intentarlo.

- "Create custom combo" / "Crear combinacion a medida": abre el teclado
  de la consola. Escribe los botones que quieras separados por espacio,
  coma o con +. Ejemplos:
      START BACK        -> START+BACK
      X+Y               -> X+Y
      A B LB RB         -> A+B+LB+RB
      LT RT L3 R3       -> LT+RT+L3+R3
  Si un boton no existe, el script te lo dice para corregirlo. Si pulsas
  Guardar, se escribe Hdd1:\t240.ini.

- "Language: English" / "Idioma: ...": permite cambiar el idioma del
  script. Al elegir otro idioma se guarda y el menu se muestra en ese
  idioma sin salir del script.

Se puede escribir en mayusculas o minusculas y no importa el orden ni
repetir un boton: se guarda limpio (por ejemplo "start, back" queda
como START+BACK).

COMO FUNCIONA LA DETECCION (RESUMEN)
------------------------------------
El script no lee el mando directamente. Le pide a t240.xex que escuche:
escribe Hdd1:\t240_learn.ini con learn=1, el plugin responde learn=2
cuando ya esta listo y, al capturar la combinacion, la deja en
Hdd1:\t240_learn.txt (combo=...). El script comprueba y limpia esos dos
ficheros temporales solo. Si t240.xex no responde en unos segundos, el
script desiste y lo explica. Mientras escucha, el plugin no cambia el
modo de video.

IDIOMAS DEL SCRIPT
------------------
English (por defecto), Espanol, Francais, Deutsch, Italiano, Portugues,
Nederlands, Norsk, Svenska, Polski, Russian, Turkce, Japanese, Korean,
Chinese (Simplified), Chinese (Traditional).

Si no existe Hdd1:\t240_combo.ini o tiene un idioma desconocido, el
script usa English. Cambiar el idioma del script no cambia el idioma de
Aurora ni el de 240p Dream, y no afecta a la combinacion de botones.

BOTONES VALIDOS
---------------
A B X Y LB RB LT RT BACK START L3 R3 UP DOWN LEFT RIGHT

Alias: SELECT = BACK; DU = UP; DD = DOWN; DL = LEFT; DR = RIGHT.
Se pueden combinar todos los que quieras con + (un solo boton tambien
vale). Por ejemplo, un arcade stick de 8 botones puede usar
A+B+X+Y+LB+RB+LT+RT, START+BACK, A+B+X+Y, etc.

COMBINACIONES DE SERIE
----------------------
- LT+RT+L3+R3   (la de siempre)
- START+BACK
- LB+RB
- LT+RT
- A+B+X+Y
- A+B
- X+Y
- LB+RB+LT+RT

NOTAS
-----
- Si no existe Hdd1:\t240.ini o no tiene una linea combo= con algun
  boton valido, queda LT+RT+L3+R3.
- Tambien puedes crear t240.ini en el PC con tools\t240_combo.bat o
  editarlo a mano.
- Es solo para el plugin en juegos nativos; dentro de 240p Dream el menu
  tiene sus propios botones.
- El script solo edita Hdd1:\t240.ini, Hdd1:\t240_combo.ini y (durante la
  deteccion) los temporales Hdd1:\t240_learn.ini y Hdd1:\t240_learn.txt.
  No toca launch.ini ni otros plugins.
