/* prfServo2.h - polynomial regression fit Servo (prfServo) Arduino Library 
 * Copyright (C) 2019 - 2025 by Stefan Grimm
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

#ifndef Arduino_h
#include <Arduino.h>
#endif

template<typename TOUT = uint16_t, typename TMATH = float>
class prfServo2ImplBase {
  public:
  prfServo2ImplBase() {}
  virtual void begin() = 0;
  virtual void end() {};
  virtual void write(uint8_t num, TOUT servoVal) = 0;
  virtual void get(TMATH** coefficients, TMATH** backlashCoefficients) const {}
  private:
  prfServo2ImplBase(const prfServo2ImplBase& s);
  prfServo2ImplBase& operator=(const prfServo2ImplBase& s);
};

template<typename TORD = uint32_t, typename TIN = float, typename TOUT = uint16_t, typename TMATH = float>
class prfServo2 {
  
  public:
  prfServo2(prfServo2ImplBase<TOUT, TMATH>* impl, TORD orderDesc, TORD orderDescBacklash)
    : _pImpl(impl), _orderDesc(orderDesc), _orderDescBacklash(orderDescBacklash) {
    memset(_currentPosIn, 0, N * sizeof(TIN));
  }
  ~prfServo2() {
    _dispose();
  }
  
  void begin() {
    _coefficients = new TMATH*[N] ();
    for(int i = 0; i < N; i++) {
      int ord = _order(i);
      _coefficients[i] = new TMATH[ord + 1] ();
    }
    _backlasheCoefficients = new TMATH*[N]();
    for (int i = 0; i < N; i++) {
      int ord2 = _orderBacklash(i);
      _backlasheCoefficients[i] = new TMATH[ord2 + 1]();
    }
    _pImpl->begin();
    _pImpl->get(_coefficients, _backlasheCoefficients);
  }
  
  void end() {
    if (!_isDisposed()) {
      _pImpl->end();
     _dispose();
    }
  }
    
  void get() {
    _pImpl->get(_coefficients, _backlasheCoefficients);
  }
  
  void write(uint8_t num, TIN pos) {

    bool movesBack = pos < _currentPosIn[num];

    TMATH servoVal = _coefficients[num][0];
    switch (_order(num)) {
      default: return;
      case 0: break;
      case 1:
        servoVal = _coefficients[num][0] + _coefficients[num][1] * pos;
        break;
      case 2:
        servoVal = _coefficients[num][0] + _coefficients[num][1] * pos + _coefficients[num][2] * pow(pos, 2);
        break;
      case 3:
        servoVal = _coefficients[num][0] + _coefficients[num][1] * pos + _coefficients[num][2] * pow(pos, 2) + _coefficients[num][3] * pow(pos, 3);
        break;
    }

    if (movesBack)
    {
      switch (_orderBacklash(num)) {
        default: return;
        case 0:
          servoVal += _backlasheCoefficients[num][0];
          break;
        case 1:
          servoVal += _backlasheCoefficients[num][0] + _backlasheCoefficients[num][1] * pos;
          break;
        case 2:
          servoVal += _backlasheCoefficients[num][0] + _backlasheCoefficients[num][1] * pos + _backlasheCoefficients[num][2] * pow(pos, 2);
          break;
        case 3:
          servoVal += _backlasheCoefficients[num][0] + _backlasheCoefficients[num][1] * pos + _backlasheCoefficients[num][2] * pow(pos, 2) + _backlasheCoefficients[num][3] * pow(pos, 3);
          break;
      }
    }

    _currentPosIn[num] = pos;
    _pImpl->write(num, (TOUT)round(servoVal));
  }
  
  private:  
  prfServo2(const prfServo2& s);
  prfServo2& operator=(const prfServo2& s);
  void _dispose() {
    if (_coefficients != 0) {
      for (int i = 0; i < N; ++i) {
        delete(_coefficients[i]);
      }
      delete(_coefficients);
      _coefficients = 0;
    }
    if (_backlasheCoefficients != 0) {
      for (int i = 0; i < N; ++i) {
        delete(_backlasheCoefficients[i]);
      }
      delete(_backlasheCoefficients);
      _backlasheCoefficients = 0;
    }
  }
  bool _isDisposed() const { return _coefficients == 0; }
  int _order(int num) const { return ( (TORD)(_orderDesc << (2 * (N-1 - num)))) >> (2 * (N-1)); }
  int _orderBacklash(int num) const { return ((TORD)(_orderDescBacklash << (2 * (N - 1 - num)))) >> (2 * (N - 1)); }
  prfServo2ImplBase<TOUT, TMATH>* _pImpl;
  TMATH** _coefficients;
  TMATH** _backlasheCoefficients;
  const TORD _orderDesc;
  const TORD _orderDescBacklash;
  static const uint8_t N = sizeof(TORD) * 4;
  TIN _currentPosIn[N];
};

#endif
