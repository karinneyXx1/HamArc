#pragma once
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace hamarc {

class HammingEncoder {
 public:
  /**
   * @brief Конструктор кодировщика.
   *
   * @param dataBitsCount Количество информационных бит (k) в блоке.
   * @param useGlobalParity Если true — добавляется глобальный бит чётности
   * (SECDED).
   *
   * @throws std::invalid_argument если dataBitsCount == 0.
   */
  explicit HammingEncoder(uint8_t dataBitsCount, bool useGlobalParity = true);
  /**
   * @brief Кодирует блок данных длиной k в кодовое слово Хэмминга длиной n.
   *
   * Располагает информационные биты в позициях, не являющихся степенями двойки,
   * затем вычисляет проверочные биты и (опционально) глобальный бит чётности.
   *
   * @param data Вектор логических значений, содержащий k информационных бит.
   * @return Вектор булевых значений длиной n — кодовое слово.
   *
   * @throws std::invalid_argument если размер входного вектора != k.
   */
  std::vector<bool> encode(const std::vector<bool>& data) const;
  /**
   * @brief Декодирует кодовое слово Хэмминга длиной n.
   *
   * Выполняет:
   *  - вычисление синдрома;
   *  - определение и исправление одиночной ошибки;
   *  - извлечение исходных k бит данных.
   *
   * @param code Вектор булевых значений длиной n.
   * @return Пара: (исправленные данные, успешность декодирования).
   *         Если обнаружена двойная ошибка, второй элемент будет false.
   *
   * @throws std::invalid_argument если размер входа != n.
   */
  std::pair<std::vector<bool>, bool> decode(
      const std::vector<bool>& code) const;

  /**
   * @brief Кодирует содержимое файла, записывая код Хэмминга в выходной поток.
   *
   * @param in  Файл-источник (байты).
   * @param out Файл-назначение (кодированные блоки).
   *
   * @return true если успешно, false при ошибке записи/чтения.
   */
  bool encodeFile(std::ifstream& in, std::ofstream& out,
                  size_t& lastBlockBits) const;

  /**
   * @brief Декодирует файл, закодированный Хэммингом, восстанавливая исходные
   * байты.
   *
   * @param in  Входной файл с кодовыми словами.
   * @param out Выходной файл исходных байт.
   *
   * @return true если успешно, false при невозможности декодирования.
   */
  std::pair<bool, size_t> decodeFile(std::ifstream& in, std::ofstream& out,
                                     size_t lastBlockBits) const;

  /**
   * @return Количество информационных бит (k).
   */
  uint8_t getDataBits() const { return k; }
  /**
   * @return Количество проверочных битов (r).
   */
  uint8_t getParityBits() const { return r; }
  /**
   * @return Общий размер кодового слова (n = k + r [+1 при SECDED]).
   */
  uint8_t getCodeBits() const { return n; }

 private:
  ///< Количество информационных бит.
  uint8_t k;
  ///< Количество проверочных бит.
  uint8_t r;
  ///< Общий размер кодового слова.
  uint8_t n;
  ///< Признак использования SECDED.
  bool globalParityEnabled;
  /**
   * @brief Вычисляет четность подмаскированных бит.
   *
   * Используется для вычисления p1, p2, p3... в классическом коде Хэмминга.
   *
   * @param bits Вектор битов, по которым считается чётность.
   * @param mask Маска вида 1<<i, выбирающая подмножество позиций.
   * @return true если количество единиц нечётное, иначе false.
   */
  bool computeParity(const std::vector<bool>& bits, int mask) const;
};
}  // namespace hamarc