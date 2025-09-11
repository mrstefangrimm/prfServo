/* prfServo.h - polynomial regression fit Servo (prfServo) Arduino Library 
 * Copyright (C) 2018-2025 by Stefan Grimm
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

#ifndef Arduino_h
#include <Arduino.h>
#endif

#include "PolynomialRegression.h"

template<typename TOUT = uint16_t, typename TMATH = float>
class prfServoImplBase {
  public:
  prfServoImplBase() {}
  virtual void begin() = 0;
  virtual void end() {};
  virtual void write(uint8_t num, TOUT servoVal) = 0;
  virtual void get(TMATH** coefficients) const {}
  virtual void put(TMATH** coefficients) {}
  private:
  prfServoImplBase(const prfServoImplBase& s);
  prfServoImplBase& operator=(const prfServoImplBase& s);
};

template<typename TORD = uint32_t, typename TIN = float, typename TOUT = uint16_t, typename TMATH = float>
class prfServo {
  
  public:
  prfServo(prfServoImplBase<TOUT, TMATH>* impl, TORD orderDesc) : _pImpl(impl), _orderDesc(orderDesc) {
  }
  ~prfServo() {
    _dispose();
  }
  
  void begin() {
    _coefficients = new TMATH*[N] ();
    for(int i = 0; i < N; i++) {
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
    
    // can be omitted with explicit template instantiation if values are float already.
    TMATH x[numSamples];
    TMATH y[numSamples];
    for (int n=0; n<numSamples; n++) {
      x[n] = positionValues[n];
      y[n] = servoValues[n];
    }
    int ord = _order(num);
    if (ord > 0) {
      TMATH coffs[ord + 1] = {0};
      PolynomialRegression::fitIt(numSamples, x, y, ord, coffs);
      
      for (int n=0; n<=ord; n++) {
        _coefficients[num][n] = coffs[n];
      }
    }
  }
  
  void put() {
    _pImpl->put(_coefficients);
  }
  
  void get() {
    _pImpl->get(_coefficients);
  }
  
  void write(uint8_t num, TIN pos) {
    int ord = _order(num);

    TMATH servoVal = _coefficients[num][0];
    switch (ord) {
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
    _pImpl->write(num, (TOUT)round(servoVal));
  }
  
  private:  
  prfServo(const prfServo& s);
  prfServo& operator=(const prfServo& s);
  void _dispose() {
    if (_coefficients != 0) {
      for (int i = 0; i < N; ++i) {
        delete(_coefficients[i]);
      }
      delete(_coefficients);
      _coefficients = 0;
    }
  }  
  bool _isDisposed() const { return _coefficients == 0; }
  int _order(int num) const { return ( (TORD)(_orderDesc << (2 * (N-1 - num)))) >> (2 * (N-1)); }
  prfServoImplBase<TOUT, TMATH>* _pImpl;
  TMATH** _coefficients;
  const TORD _orderDesc;
  static const uint8_t N = sizeof(TORD) * 4;

};

#endif
