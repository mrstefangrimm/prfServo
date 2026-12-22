/* prfServo2.h - polynomial regression fit Servo (prfServo) Arduino Library 
 * Copyright (C) 2019 - 2026 by Stefan Grimm
 *
 * This Library is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This Library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with the prfServo Library.  If not, see
 * <http://www.gnu.org/licenses/>.
 */

#ifndef prfServo2_h
#define prfServo2_h

#include <inttypes.h>

template<typename TOUT = uint16_t, typename TMATH = float>
class prfServo2ImplBase {
  public:
  prfServo2ImplBase() {}
  prfServo2ImplBase(const prfServo2ImplBase&) = delete;
  prfServo2ImplBase& operator=(const prfServo2ImplBase&) = delete;
  prfServo2ImplBase(prfServo2ImplBase&&) = delete;
  prfServo2ImplBase& operator=(prfServo2ImplBase&&) = delete;
  virtual ~prfServo2ImplBase() {}
  virtual void begin() = 0;
  virtual void end() {};
  virtual void write(uint8_t num, TOUT servoVal) = 0;
  virtual void get(TMATH** coefficients, TMATH** backlashCoefficients) const {}
};

template<typename TORD = uint32_t, typename TIN = float, typename TOUT = uint16_t, typename TMATH = float>
class prfServo2 {

  public:
  prfServo2(prfServo2ImplBase<TOUT, TMATH>* impl, TORD orderDesc, TORD orderDescBacklash)
    : _pImpl(impl), _coefficients(0), _backlashCoefficients(0),
      _orderDesc(orderDesc), _orderDescBacklash(orderDescBacklash),
      _movingBackMask(0) {
    memset(_currentPosIn, 0, N * sizeof(TIN));
  }
  prfServo2(const prfServo2&) = delete;
  prfServo2& operator=(const prfServo2&) = delete;
  prfServo2(prfServo2&&) = delete;
  prfServo2& operator=(prfServo2&&) = delete;
  ~prfServo2() {
    _dispose();
  }

  void begin() {
    _dispose();
    _coefficients = new TMATH*[N] ();
    for (int i = 0; i < N; i++) {
      int ord = _order(i);
      _coefficients[i] = new TMATH[ord + 1] ();
    }
    _backlashCoefficients = new TMATH*[N] ();
    for (int i = 0; i < N; i++) {
      int ord2 = _orderBacklash(i);
      _backlashCoefficients[i] = new TMATH[ord2 + 1] ();
    }
    _movingBackMask = 0;
    memset(_currentPosIn, 0, N * sizeof(TIN));
    _pImpl->begin();
    _pImpl->get(_coefficients, _backlashCoefficients);
  }

  void end() {
    if (!_isDisposed()) {
      _pImpl->end();
      _dispose();
    }
  }

  void get() {
    if (!_isDisposed()) {
      _pImpl->get(_coefficients, _backlashCoefficients);
    }
  }

  void write(uint8_t num, TIN pos) {
    if (_isDisposed() || num >= N) {
      return;
    }

    const TIN currentPos = _currentPosIn[num];
    const uint16_t posBit = (uint16_t)(1 << num);
    if (pos < currentPos) {
      _movingBackMask |= posBit;
    } else if (pos > currentPos) {
      _movingBackMask &= static_cast<uint16_t>(~posBit);
    }
    const bool movesBack = (_movingBackMask & posBit) != 0;

    TMATH x = (TMATH)pos;
    TMATH servoVal = _coefficients[num][0];
    switch (_order(num)) {
      default: return;
      case 0: break;
      case 1:
        servoVal = _coefficients[num][0] + x * _coefficients[num][1];
        break;
      case 2:
        servoVal = _coefficients[num][0] + x * (_coefficients[num][1] + x * _coefficients[num][2]);
        break;
      case 3:
        servoVal = _coefficients[num][0] + x * (_coefficients[num][1] + x * (_coefficients[num][2] + x * _coefficients[num][3]));
        break;
    }

    if (movesBack) {
      switch (_orderBacklash(num)) {
        default: return;
        case 0:
          servoVal += _backlashCoefficients[num][0];
          break;
        case 1:
          servoVal += _backlashCoefficients[num][0] + x * _backlashCoefficients[num][1];
          break;
        case 2:
          servoVal += _backlashCoefficients[num][0] + x * (_backlashCoefficients[num][1] + x * _backlashCoefficients[num][2]);
          break;
        case 3:
          servoVal += _backlashCoefficients[num][0] + x * (_backlashCoefficients[num][1] + x * (_backlashCoefficients[num][2] + x * _backlashCoefficients[num][3]));
          break;
      }
    }

    _currentPosIn[num] = pos;
    if (static_cast<TOUT>(-1) > static_cast<TOUT>(0) && servoVal < (TMATH)0) {
      servoVal = (TMATH)0;
    }
    _pImpl->write(num, (TOUT)round(servoVal));
  }

  private:
  void _dispose() {
    if (_coefficients != 0) {
      for (int i = 0; i < N; ++i) {
        delete[] _coefficients[i];
      }
      delete[] _coefficients;
      _coefficients = 0;
    }
    if (_backlashCoefficients != 0) {
      for (int i = 0; i < N; ++i) {
        delete[] _backlashCoefficients[i];
      }
      delete[] _backlashCoefficients;
      _backlashCoefficients = 0;
    }
  }
  bool _isDisposed() const { return _coefficients == 0; }
  int _order(int num) const { return (int)((_orderDesc >> (2 * num)) & 0x03); }
  int _orderBacklash(int num) const { return (int)((_orderDescBacklash >> (2 * num)) & 0x03); }
  prfServo2ImplBase<TOUT, TMATH>* _pImpl;
  TMATH** _coefficients;
  TMATH** _backlashCoefficients;
  const TORD _orderDesc;
  const TORD _orderDescBacklash;
  static const uint8_t N = sizeof(TORD) * 4;
  uint16_t _movingBackMask;
  TIN _currentPosIn[N];
};

#endif
