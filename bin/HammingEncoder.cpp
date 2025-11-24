#include "HammingEncoder.h"

#include "BitStream.h"

namespace hamarc {

HammingEncoder::HammingEncoder(uint8_t dataBitsCount, bool useGlobalParity)
    : k(dataBitsCount), globalParityEnabled(useGlobalParity) {
  if (k == 0) {
    throw std::invalid_argument("HammingEncoder: dataBitsCount must be > 0");
  }

  // Находим минимальное r: 2^r ≥ k + r + 1
  r = 0;
  while ((1u << r) < (k + r + 1)) {
    ++r;
  }

  // Общий размер кодового слова: k + r (+1 для глобальной чётности)
  n = static_cast<uint8_t>(k + r + (globalParityEnabled ? 1 : 0));
}

bool HammingEncoder::computeParity(const std::vector<bool>& code,
                                   int mask) const {
  bool p = false;
  int dataEnd = n - (globalParityEnabled ? 1 : 0);  // без p0

  // Учитываем ВСЕ биты (и проверочные, и информационные),
  // чьи позиции (1-based) удовлетворяют (pos & mask) != 0
  for (int pos = 1; pos <= dataEnd; ++pos) {
    if (pos & mask) {
      p ^= code[pos - 1];
    }
  }
  return p;
}

std::vector<bool> HammingEncoder::encode(const std::vector<bool>& data) const {
  if (data.size() != k) {
    throw std::invalid_argument("HammingEncoder::encode() input size != k");
  }

  std::vector<bool> code(n, false);

  // 1. Размещаем информационные биты в позициях, не являющихся степенями двойки
  int dataIndex = 0;
  int dataEnd = n - (globalParityEnabled ? 1 : 0);
  for (int pos = 1; pos <= dataEnd; ++pos) {
    if ((pos & (pos - 1)) != 0) {  // не степень двойки
      code[pos - 1] = data[dataIndex++];
    }
  }

  // 2. Вычисляем проверочные биты p1, p2, ...
  for (int i = 0; i < r; ++i) {
    int mask = 1 << i;
    bool p = computeParity(code, mask);
    code[mask - 1] = p;
  }

  // 3. Глобальный бит чётности p0 (SECDED)
  if (globalParityEnabled) {
    bool p0 = false;
    for (int i = 0; i < n - 1; ++i) {
      p0 ^= code[i];
    }
    code[n - 1] = p0;
  }

  return code;
}

std::pair<std::vector<bool>, bool> HammingEncoder::decode(
    const std::vector<bool>& code) const {
  if (code.size() != n) {
    throw std::invalid_argument("HammingEncoder::decode() input size != n");
  }

  std::vector<bool> c = code;

  int dataEnd = n - (globalParityEnabled ? 1 : 0);

  // 1. Синдром
  int syndrome = 0;
  for (int i = 0; i < r; ++i) {
    int mask = 1 << i;
    if (computeParity(c, mask)) {
      syndrome |= mask;
    }
  }

  // 2. Глобальная чётность (для SECDED)
  bool globalParity = false;
  if (globalParityEnabled) {
    for (bool b : c) {
      globalParity ^= b;
    }
  }

  bool success = true;

  if (globalParityEnabled) {
    if (syndrome == 0 && !globalParity) {
      // ошибок нет
    } else if (syndrome != 0 && globalParity) {
      // одиночная ошибка в битах 1..dataEnd
      int errorPos = syndrome;  // 1-based
      if (errorPos >= 1 && errorPos <= dataEnd) {
        c[errorPos - 1] = !c[errorPos - 1];
      } else {
        // за пределами — теоретически не должно быть
        success = false;
      }
    } else if (syndrome == 0 && globalParity) {
      // ошибка только в глобальном бите p0 — данные не трогаем
      // можно было бы и flip p0, но на данные это не влияет
    } else if (syndrome != 0 && !globalParity) {
      // двойная ошибка → не исправима
      success = false;
    }
  } else {
    // Без SECDED — просто исправляем одиночную ошибку по синдрому
    if (syndrome != 0) {
      int errorPos = syndrome;
      if (errorPos >= 1 && errorPos <= dataEnd) {
        c[errorPos - 1] = !c[errorPos - 1];
      }
    }
  }

  // 3. Извлекаем k информационных битов
  std::vector<bool> decoded;
  decoded.reserve(k);

  for (int pos = 1; pos <= dataEnd; ++pos) {
    if ((pos & (pos - 1)) != 0) {  // не степень двойки
      decoded.push_back(c[pos - 1]);
    }
  }

  return {decoded, success};
}

// ========================= encodeFile / decodeFile =========================

bool HammingEncoder::encodeFile(std::ifstream& in, std::ofstream& out,
                                size_t& lastBlockBits) const {
  BitStream bsIn(&in);
  BitStream bsOut(&out);

  std::vector<bool> dataBits;
  dataBits.reserve(k);

  lastBlockBits = 0;

  while (true) {
    // читаем до k бит (может быть меньше в последнем блоке)
    if (!bsIn.readBits(dataBits, k)) {
      // EOF до первого бита → конец файла
      break;
    }

    if (dataBits.size() < k) {
      // неполный последний блок
      lastBlockBits = dataBits.size();
      dataBits.resize(k, false);  // добиваем нулями
    }

    // кодируем k → n
    auto encoded = encode(dataBits);
    bsOut.writeBits(encoded);

    if (lastBlockBits > 0) {
      // это был последний (короткий) блок
      break;
    }
  }

  bsOut.flush();
  return true;
}

std::pair<bool, size_t> HammingEncoder::decodeFile(std::ifstream& in,
                                                   std::ofstream& out,
                                                   size_t lastBlockBits) const {
  BitStream bsIn(&in);

  std::vector<bool> codeword;
  codeword.reserve(n);

  std::vector<bool> allBits;
  size_t total_corrected_errors = 0;  // счетчик ИСПРАВЛЕННЫХ ошибок
  bool overall_success = true;        // общий успех декодирования

  // 1. Декодируем все кодовые слова и накапливаем k-битные блоки
  while (true) {
    if (!bsIn.readBits(codeword, n)) {
      break;
    }
    if (codeword.size() != n) {
      break;
    }
    auto [decoded, ok] = decode(codeword);

    if (!ok) {
      // НЕИСПРАВИМАЯ ошибка (двойная ошибка при SECDED)
      overall_success = false;
      // Прерываем декодирование или продолжаем с некорректными данными?
      // Обычно лучше прервать, но для статистики можно продолжить
      // break; // если хотим прервать при первой неисправимой ошибке
    } else {
      // Проверяем, была ли исправлена ошибка
      auto reencoded = encode(decoded);
      if (reencoded != codeword) {
        // Была исправлена одиночная ошибка
        total_corrected_errors++;
      }
      // Если reencoded == codeword, то ошибок не было
    }

    allBits.insert(allBits.end(), decoded.begin(), decoded.end());
  }

  // 2. Если есть неисправимые ошибки - возвращаем false
  if (!overall_success) {
    return {false, total_corrected_errors};
  }

  // 3. Срезаем добитые нули в последнем блоке, если он был неполным
  if (lastBlockBits != 0 && lastBlockBits < k) {
    size_t padBits = k - lastBlockBits;
    if (allBits.size() >= padBits) {
      allBits.resize(allBits.size() - padBits);
    }
  }

  // 4. Пакуем биты в байты
  size_t i = 0;
  while (i + 7 < allBits.size()) {
    uint8_t byte = 0;
    for (int b = 0; b < 8; ++b, ++i) {
      byte = static_cast<uint8_t>((byte << 1) | (allBits[i] ? 1 : 0));
    }
    out.put(static_cast<char>(byte));
  }

  // Возвращаем успешность и количество ИСПРАВЛЕННЫХ ошибок
  return {true, total_corrected_errors};
}

}  // namespace hamarc
