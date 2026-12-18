======================================================================
 240p Dream - Instalador para PC
======================================================================

DESCARGA
--------
Puedes descargar 240pDream_Installer.exe desde la ultima release:
    https://github.com/Tupapa2712/xbox360-240p-plugin/releases/latest
Tambien esta en la carpeta Installer de la copia local del proyecto.

Forma facil de instalar o actualizar 240p Dream y el plugin t240.xex
desde el ordenador, sin copiar archivos a mano. Es una opcion mas,
ademas de la instalacion manual con el ZIP.

COMO SE USA
-----------
1. Ejecuta 240pDream_Installer.exe (o Instalar_240pDream.bat).
2. Elige el tipo de hack:
   - RGH 1/2/3 / JTAG: plugin en launch.ini de Hdd1:.
   - ABadAvatar / XeUnshackle: plugin en launch.ini del USB de arranque
     (Usb0). El instalador lo busca solo (UsbN por FTP, o la unidad con
     launch.ini en modo disco).
   - Peer Pressure (EXPERIMENTAL, en rojo): no usa launch.ini; el plugin
     se registra en pploader.ini (el que ya exista en Usb: o Hdd:; si no
     hay, se crea en Hdd:). El plugin se instala en Hdd1:\plugins\t240.xex
     y 240p Dream en Hdd1:\Emulators\240p Dream. Peer Pressure usa
     PPLoader para cargar plugins. NO ha sido verificado con t240.xex:
     puede ser inestable, no cargar o chocar con los parches del softmod.
     Usalo bajo tu propio riesgo; el instalador pide confirmacion.
     Detalles de PPLoader (comprobados con su codigo v1.2): lee pploader.ini
     de Usb: y si no existe de Hdd: (solo al arrancar, asi que hay que
     reiniciar); seccion [Plugins] y claves Plugin1..Plugin5; las rutas se
     escriben como Hdd:\plugins\t240.xex (PPLoader crea el alias
     Hdd: = particion 1, y Usb:/Usb0: = Mass0); t240.xex es sysdll igual
     que los plugins de PPLoader. Si no existe pploader.ini, PPLoader crea
     uno por defecto con Plugin1 = Hdd:\PeerPressure\xbdm.xex (su xbdm
     parcheado); el instalador crea ese mismo contenido y anade t240.xex
     en Plugin2. Si ya existe, lo conserva y anade t240.xex en el siguiente
     hueco libre.
3. Elige el destino:
   - Un disco/unidad montada en este PC (la raiz de Hdd1), o
   - Por FTP: IP de la Xbox, usuario y clave.
4. Elige el origen:
   - Descargar la ultima version de GitHub, o
   - Un ZIP local (por ejemplo el 240p-Dream-vX.Y-...zip que tengas).
5. Pulsa "Comprobar versiones": te dice que version tienes instalada
   y cual es la ultima.
6. Pulsa "Leer plugins": muestra los slots plugin1..plugin5 y lo que
   tiene cada uno (DashLaunch launch.ini o pploader.ini). Elige en el
   desplegable el slot para t240.xex, o deja "Automatico" (usa el mismo
   slot si ya estaba, o el primer libre).
7. Pulsa "Instalar / Actualizar".

QUE HACE
--------
- Detecta versiones anteriores (LEEME_vX.Y.txt, VERSION.txt o el hash
  de default.xex), muestra la version detectada y la nueva, y
  actualiza todo (emulador, plugin, Toggle xbGuard) a la ultima.
- Si t240.xex ya estaba en un slot, lo sobrescribe ahi. Si eliges un
  slot ocupado por otro plugin, lo avisa y no lo pisa: elige otro.
- Copia 240p Dream a Hdd1:\Emulators\240p Dream.
- Copia t240.xex al mismo sitio que ya use launch.ini/pploader.ini, o a
  Hdd1:\plugins\t240.xex si no existe, y anade el pluginN en un slot
  libre de [Plugins]. En ABadAvatar/XeUnshackle/N Peer Pressure la
  aplicacion va a Hdd1 y el fichero que se toca es launch.ini (USB) o
  pploader.ini (Usb:/Hdd:).
- Conserva por defecto tus ajustes (salvia.cfg, retropad.ini, config,
  ROMs, BIOS y datos): no los sobrescribe.
- Opcional: instala Toggle xbGuard y el script T240Combo en la carpeta
  de scripts de Aurora que detecte (por ejemplo
  Hdd1:\AuroraLaunch\User\Scripts\Utility\T240Combo si Aurora esta en
  Hdd1:\AuroraLaunch, o Hdd1:\Aurora\Scripts\T240Combo si esta en
  Hdd1:\Aurora). T240Combo permite elegir, detectar (pulsando los botones
  en el mando, con t240.xex v3.2) o crear la combinacion de botones de
  t240.xex desde la propia Xbox (tambien en el ZIP: carpeta T240Combo). El
  script esta en ingles por defecto y su interfaz se puede cambiar a 16
  idiomas desde el propio menu; la eleccion se guarda en
  Hdd1:\t240_combo.ini.
- Antes de tocar launch.ini guarda una copia: launch.ini.t240.old.

NOTAS
-----
- No incluye ROMs ni BIOS.
- t240.xex y 240p Dream se instalan por separado; puedes marcar o
  desmarcar cada uno.
- El ZIP local se usa para probar una version antes de publicarla:
  selecciona tambien el t240.xex local si quieres ese plugin.
