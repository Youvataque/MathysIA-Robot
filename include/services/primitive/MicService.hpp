#pragma once

#include "ESP_I2S.h"
#include "config/Pins.hpp"
#include "hal/i2s_types.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>

////////////////////////////////////////////////////////////////////////////////
// Service gérant la capture audio I2S du micro INMP441 (16 kHz mono 32-bit)
// et sa conversion en échantillons PCM 16-bit.
class MicService {
private:
  I2SClass& _i2s;
  float _moyenne = 0.0f;
  bool _isFirstValue = true;

  //////////////////////////////////////////////////////////////////////////////
  // Lit un bloc d'octets bruts depuis le bus I2S dans un tampon int32_t
  // et retourne le nombre d'octets effectivement lus.
  size_t convertAndListen(int32_t *buffer, size_t nbByteToRead) {
      size_t bytesReallyReaded = _i2s.readBytes(
          reinterpret_cast<char *>(buffer),
          nbByteToRead
      );

      return bytesReallyReaded;
  }

  //////////////////////////////////////////////////////////////////////////////
  // Met à jour la moyenne glissante (EMA) estimant le décalage continu du mic.
  void updateMoyenne(int16_t value) {
      if (_isFirstValue) {
          _moyenne = value;
          _isFirstValue = false;
      } else {
          _moyenne = _moyenne * 0.995f + value * 0.005f;
      }
  }

  //////////////////////////////////////////////////////////////////////////////
  // Soustrait le décalage continu estimé et borne l'échantillon en int16_t.
  int16_t fixMicDefault(int16_t value) {
      float tempVal = value - _moyenne;
      return static_cast<int16_t>(std::clamp<float>(tempVal, INT16_MIN, INT16_MAX));
  }

  //////////////////////////////////////////////////////////////////////////////
  // Convertit un lot d'échantillons 32-bit en 16-bit (>> 16) et les copie
  // dans le tampon résultat à partir de l'indice position.
  void mergeTabInResult(int32_t *tab, int16_t *result, size_t position, size_t size) {
      for (size_t x = 0; x < size; x++) {
          int16_t tempVal = tab[x] >> 16;

          updateMoyenne(tempVal);
          result[x + position] = fixMicDefault(tempVal);
      }
  }

public:
  //////////////////////////////////////////////////////////////////////////////
  // Initialise MicService avec une référence vers l'interface I2SClass.
  MicService(I2SClass& i2s): _i2s(i2s) {}

  //////////////////////////////////////////////////////////////////////////////
  // Configure les broches I2S du micro et démarre le bus en 16 kHz 32-bit left.
  void begin() {
      _i2s.setPins(Pins::MIC_SCK, Pins::MIC_WS, -1, Pins::MIC_SD);
      _i2s.begin(
          I2S_MODE_STD,
          16000,
          I2S_DATA_BIT_WIDTH_32BIT,
          I2S_SLOT_MODE_MONO,
          I2S_STD_SLOT_LEFT
      );
  }

  //////////////////////////////////////////////////////////////////////////////
  // Capture sampleCount échantillons audio par lots de 256 et remplit result
  // avec les échantillons PCM 16-bit convertis.
  void listen(int16_t *result, size_t sampleCount) {
      constexpr size_t bufferSize = 256;
      int32_t buffer[bufferSize];

      size_t nbOfCelluls = (sampleCount + bufferSize - 1) / bufferSize;
      for (size_t x = 0; x < nbOfCelluls; x++) {
          size_t bytesReallyReaded = convertAndListen(
              buffer,
              (x < nbOfCelluls - 1 ? bufferSize : sampleCount -  bufferSize * x) * sizeof(int32_t)
          );

          mergeTabInResult(
              buffer,
              result,
              x * bufferSize,
              bytesReallyReaded / sizeof(int32_t)
          );
      }
  }
};
