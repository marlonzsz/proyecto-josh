# proyecto-josh

Intento de arrancar el kernel de Apple (XNU) y despues iPadOS en una Dragon Touch K10 (MediaTek MT8163). El nombre es por Josh, un gato.

- `arranque/`: codigo propio que corre en la tablet: pasa el procesador a 64 bits, despierta los 4 nucleos y enciende memoria virtual y caches. Probado en la tablet.
- `board.toml`, `configs/`: configuracion del kernel para [UniXNU](https://github.com/UniXNU/UniXNU).
- `preparar.sh`: trae en revisiones fijas las piezas de otros proyectos. Port de referencia: [UniXNU-a04br3](https://github.com/mouseos/UniXNU-a04br3).

Este repositorio no contiene archivos de Apple.
