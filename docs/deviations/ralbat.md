# RalBat — cambios propios en soh

Cambios de RalBat traídos de `RalBat92/soh-rando`. Consérvalos en las mezclas con upstream.

- `soh/soh/Enhancements/customequipment.cpp`: Link adulto sin espada ya no dibuja la funda en la espalda
  (`DrawSwordlessAdultBack`, en el juego y en la pausa).
- `soh/soh/resource/importer/AudioSoundFontFactory.cpp`: en los soundfonts binarios, un efecto de sonido usa el
  `tuning` propio del sample si el sample lo trae (necesario para reemplazar sonidos con WAV de otra frecuencia,
  como el mod `michi_tanga_rey_zora_sonido.o2r`).
- Objetos de randomizer (Esencia Feérica, Emblema de Agilidad, notas de ocarina por canción) y sus modelos 3D:
  ver `docs/OBJETOS_RALBAT.md`. Los valores nuevos de `RG_*`, `RSK_*`, `RAND_INF_*` y `RHT_*` van al final de cada
  enum, después de los de ComboShip, para no mover valores guardados. Con las tres opciones apagadas (por defecto)
  la lógica no consulta los objetos nuevos (`JumpAttackDistance`, `CanBreakCrates`, `CanBonkTrees` revisan la
  opción primero), así que el pool y la lógica son los mismos que sin este cambio.
