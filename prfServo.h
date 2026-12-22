/* prfServo.h - polynomial regression fit Servo (prfServo) Arduino Library 
 * Copyright (C) 2018-2026 by Stefan Grimm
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

#ifndef prfServo_h
#define prfServo_h

#include <inttypes.h>
#include "PolynomialRegression.h"

template<typename TOUT = uint16_t, typename TMATH = float>
class prfServoImplBase {
  public:
  prfServoImplBase() {}
  prfServoImplBase(const prfServoImplBase&) = delete;
  prfServoImplBase& operator=(const prfServoImplBase&) = delete;
  prfServoImplBase(prfServoImplBase&&) = delete;
  prfServoImplBase& operator=(prfServoImplBase&&) = delete;
  virtual ~prfServoImplBase() {}
  virtual void begin() = 0;
  virtual void end() {};
  virtual void write(uint8_t num, TOUT servoVal) = 0;
  virtual void get(TMATH** coefficients) const {}
  virtual void put(TMATH** coefficients) {}
};

template<typename TORD = uint32_t, typename TIN = float, typename TOUT = uint16_t, typename TMATH = float>
class prfServo {

  public:
  prfServo(prfServoImplBase<TOUT, TMATH>* impl, TORD orderDesc)
    : _pImpl(impl), _coefficients(0), _orderDesc(orderDesc) {
  }
  prfServo(const prfServo&) = delete;
  prfServo& operator=(const prfServo&) = delete;
  prfServo(prfServo&&) = delete;
  prfServo& operator=(prfServo&&) = delete;
  ~prfServo() {
    _dispose();
  }

  void begin() {
    _dispose();
    _coefficients = new TMATH*[N] ();
    for (int i = 0; i < N; i++) {
      int ord = _order(i);
      _coefficients[i] = new TMATH[ord + 1] ();
    }
    _pImpl->begin();
    _pImpl->get(_coefficients);
  }

  void end() {
    if (!_isDisposed()) {
      _pImpl->put(_coefficients);
      _pImpl->end();
      _dispose();
    }
  }

  void calcCoefficients(uint8_t num, int numSamples, const TIN* positionValues, const TOUT* servoValues) {
    if (_isDisposed() || num >= N || numSamples <= 0) {
      return;
    }

    // can be omitted with explicit template instantiation if values are float already.
    TMATH x[numSamples];
    TMATH y[numSamples];
    for (int n=0; n<numSamples; n++) {
      x[n] = positionValues[n];
      y[n] = servoValues[n];
    }
    int ord = _order(num);
    if (ord > 0) {
      TMATH coffs[4] = {0};
      PolynomialRegression::fitIt(numSamples, x, y, ord, coffs);
      
      for (int n=0; n<=ord; n++) {
        _coefficients[num][n] = coffs[n];
      }
    }
  }

  void put() {
    if (!_isDisposed()) {
      _pImpl->put(_coefficients);
    }
  }

  void get() {
    if (!_isDisposed()) {
      _pImpl->get(_coefficients);
    }
  }

  void write(uint8_t num, TIN pos) {
    if (_isDisposed() || num >= N) {
      return;
    }

    int ord = _order(num);
    TMATH x = (TMATH)pos;
    TMATH servoVal = _coefficients[num][0];
    switch (ord) {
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
  }
  bool _isDisposed() const { return _coefficients == 0; }
  int _order(int num) const { return (int)((_orderDesc >> (2 * num)) & 0x03); }
  prfServoImplBase<TOUT, TMATH>* _pImpl;
  TMATH** _coefficients;
  const TORD _orderDesc;
  static const uint8_t N = sizeof(TORD) * 4;

};

#endif
