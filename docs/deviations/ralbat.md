# RalBat — cambios propios en soh

Cambios de RalBat traídos de `RalBat92/soh-rando`. Consérvalos en las mezclas con upstream.

- `soh/soh/Enhancements/customequipment.cpp`: Link adulto sin espada ya no dibuja la funda en la espalda
  (`DrawSwordlessAdultBack`, en el juego y en la pausa).
- `soh/soh/resource/importer/AudioSoundFontFactory.cpp`: en los soundfonts binarios, un efecto de sonido usa el
  `tuning` propio del sample si el sample lo trae (necesario para reemplazar sonidos con WAV de otra frecuencia,
  como el mod `michi_tanga_rey_zora_sonido.o2r`).
