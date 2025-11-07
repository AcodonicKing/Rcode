# R-code Documentation

**R-code** is a lightweight command language inspired by G-code, designed to parse functions with parameters from character streams efficiently and with minimal memory use.
Unlike G-code (which uses *function first, parameters after*), R-code reverses the order — **value first, then function character** — eliminating the need to buffer parameters before execution.

---

## Overview

* **Value accumulator** is a 32-bit signed integer.
* Values are written before function characters.
* The character `R` resets the accumulator to `0` but is **optional**.
* Values support **decimal**, **binary**, and **hexadecimal-like (base-16)** characters.
* **Negative values** are written with `-` **after** the number.
* Once a non-value character is encountered, it is treated as a **function command**.

Example:

```
R100X   → Calls function 'X' with value 100  
R56-F   → Calls 'F' with value -56  
R45YF   → Valls function 'Y' with value 45 and then function 'F' with the same value.
```

---

## Value Encoding Rules

### Character → Base Mapping

| Base | Characters | Meaning |
| - | - | - |
| 10 | `0–9` | Decimal digits 0–9 |
| 16 | `a–p` | Hex-like digits 0–15 (`a=0`, `p=15`) |
| 2 | `q r` | Binary (q=0, r=1) |

### Value Accumulation

On each numeric character `c`:

```
value = value * base(c) + numeric_value(c)
```

Mixed bases allowed (but discouraged for readability):

```
R1gr = 45:
0*10 + 1 = 1
1*16 + 6 = 22
22*2 + 1 = 45
```

---

## Negative Number Handling

Negative sign `-` **comes after the value**:

| Input | Result |
| - | - |
| `R56-` | -56 |
| `R-56` | 56  (−0 then +56) |
| `R23-41` | (((23 → -23) × 10 + 4) × 10 + 1) = **-2259** |

Alternatively, negative values can be given in **two’s complement** (full 32-bit):

```
Rppppppop   -> 0xFFFFFFEF (decimal -17)
```

---

## C++ Implementation

Include:

```cpp
#include <rcode.h>
```

### **Namespace Contents**

#### Variables

| Variable | Description |
| - | - |
| `int32_t rcode::integer` | Value accumulator |
| `uint8_t rcode::counter` | Used when outputting hex; starts at `8` |

#### Functions

```cpp
bool rcode::character(uint8_t c);
int32_t rcode::getWhole();

uint8_t rcode::getIntegerHexCharacter(int32_t i);
uint8_t rcode::getSIntegerHexCharacter(int32_t i);
uint8_t rcode::getIntegerHexCharacter();
uint8_t rcode::getSIntegerHexCharacter();

void rcode::setInteger();
void rcode::setInteger(int32_t i);

bool rcode::allIntegerCharactersSent();
```

| Function | Purpose |
| - | - |
| `character(c)` | Processes input `c`; returns `true` if it is a function character. |
| `getWhole()` | Returns current value accumulator. |
| `getIntegerHexCharacter(i)` | Returns next hex-character of integer `i` in R-code format (2’s complement if negative); decrements `rcode::counter`. |
| `getIntegerHexCharacter()` | Same as above but uses `rcode::integer`. |
| `getSIntegerHexCharacter(i)` | Returns next hex-character of integer `i` in R-code format (adds `-` at the end if negative); decrements `rcode::counter`. |
| `getSIntegerHexCharacter()` | Same as above but uses `rcode::integer`. |
| `setInteger()` | Resets `rcode::counter` to 8 for sending a new value. |
| `setInteger(i)` | Sets `rcode::integer` to `i` and resets `rcode::counter`. |
| `allIntegerCharactersSent()` | Returns `true` when the last value has fully been serialized (`rcode::counter == 8`). |

---

## Example: Reading Commands

```cpp
#include <iostream>
#include <cstdint>
#include <rcode.h>

void function(){
    std::cout << "Value accumulator: " << rcode::getWhole() << std::endl;
}

uint8_t chr = 0;
const uint8_t command[] = "R578F";

uint8_t getCharacter(){ return command[chr++]; }
bool available(){ return chr < sizeof(command) - 1; }

int main(){
    while(available()){
        uint8_t c = getCharacter();
        if (!rcode::character(c))
            continue;
        if (c == 'F')
            function(); // Process value
    }
    return 0;
}
```
Output: `Value accumulator: 578`

---

## Example: Sending a command

```cpp
#include <iostream>
#include <cstdint>
#include <rcode.h>

int32_t value = 478142;

void send(uint8_t c){
    std::cout << (char)c;
}

int main(){
    send('R');               // Reset value
    rcode::setInteger(value);

    do {
        send(rcode::getIntegerHexCharacter());
    } while (!rcode::allIntegerCharactersSent());

    send('F');               // Function command
    return 0;
}
```
Output: `RaaahelloF`

---

## Summary of Key Advantages

- No need to buffer parameters → **minimal RAM usage**
- Simple parser → ideal for embedded systems / serial protocols
- Supports fast function triggers
- Base 2/10/16 input with minimal overhead
- Symmetric “send & receive” numeric encoding

---

## Nummeric Character Lookup Table

| Base 2 | Base 10 | Base 16 | Value |
| - | - | - | - |
| q | 0 | a | 0 |
| r | 1 | b | 1 |
|   | 2 | c | 2 |
|   | 3 | d | 3 |
|   | 4 | e | 4 |
|   | 5 | f | 5 |
|   | 6 | g | 6 |
|   | 7 | h | 7 |
|   | 8 | i | 8 |
|   | 9 | j | 9 |
|   |   | k | 10 |
|   |   | l | 11 |
|   |   | m | 12 |
|   |   | n | 13 |
|   |   | o | 14 |
|   |   | p | 15 |


# Floating R-code Documentation

## Overview

**Floating R-code** extends the original integer-based **R-code** language to support **floating-point numbers and rational fractions**, while still operating entirely using integer arithmetic (no binary floating-point errors).

It introduces:

* `.` — to start fractional part accumulation
* `/` — to convert the accumulated number into a **fraction (numerator/denominator)**

Floating R-code retains full compatibility with **basic R-code**, while allowing precise decimal representation.

---

## Value Accumulators

Floating R-code uses **three accumulators** instead of one:

```cpp
int32_t  integer  = 0;  // Whole number part
int32_t  fraction = 0;  // Digits after decimal
uint32_t divisor  = 0;  // Denominator
```

---

## Parsing Rules

### Integer Mode (Default)

Until `.` or `/` is encountered, every digit updates the `integer`:

```
integer = integer * base + digit
```

Example:
`R56` → `integer = 56`

---

### Fraction Mode (`.` encountered)

Once `.` appears:

* `divisor = 1`
* Subsequent digits go to `fraction`
* Each digit multiplies fraction and divisor by the base

Example: `R56.72`

| Character | integer | fraction | divisor |
| - | - | - | - |
| R | 0 | 0 | 0 |
| 5 | 5 | 0 | 0 |
| 6 | 56 | 0 | 0 |
| . | 56 | 0 | 1 |
| 7 | 56 | 7 | 10 |
| 2 | 56 | 72 | 100 |

Final value = `56 + 72 / 100 = 56.72`

Shortcut: `R.7 = 0.7`

---

### Rational Division Mode (`/` encountered)

Upon encountering `/`, Floating R-code treats the number as a **fraction numerator** over the **integer part**.

Mechanism:

1. Parse value normally
2. At `/`:

   ```
   divisor = integer;
   integer = 0;
   ```
3. Result = `fraction / divisor`

Example: `R3.2/`

| Step | integer | fraction | divisor |
| - | - | - | - |
| R3.2 | 3 | 2 | 10 |
| `/` | 0 | 2 | 3 |

Result = `2 / 3 ≈ 0.66(6)`

Other examples:

| Input       | Result | Reason                        |
| ----------- | ------ | ----------------------------- |
| `R1/328`    | 0.328  | 1/ → 328/1000 = 0.328         |
| `R1000.23/` | 0.023  | 23/1000                       |
| `R2/5`     | 0.25   | divisor = 2, at 5 →  fraction = 5, divisor = divisor(2) * 10 = 20 →  5/20|

---

## Negatives (`-`) in Floating R-code

`-` negates both **integer** and **fraction** values *together*. Placement affects the result.

| Input | Result | Explanation |
| - | - | - |
| `R3.6-` | -3.6 | Negates 3.6 |
| `R3-.6` | -2.4 | `3 → -3`, then `+0.6`: -2.4 |
| `R3-2.3` | -27.7 | 3 → -3, then -30 + 2.3 |
| `R4.8-3` | -4.77  | 4.8 gets negated, then +0.3 |

---

## Edge Cases & Warnings

| Case | Result |
| - | - |
| More than 7 hex / 9 decimal fraction digits | `divisor` overflows → incorrect value |
| Multiple `.` | Resets divisor; fractional parts accumulate (e.g. `R9.4.7 = 10.3`) |
| Multiple `/` | Second `/` makes `divisor = 0` → invalid |
| `R/45.32` | Interpreted as 45.32 (since divisor is zero initially) |
| `R7/.5` | → 0.5 (integer ignored due to `/` + `.` reset) |
| Division by 0 | Only the integer part is returned |
| Using `/` when integer = 0 | Causes divisor = 0; avoid. |

---

## Namespace: `rcode`

### Internal Variables

```cpp
int32_t integer = 0;   // Integer part of the value
int32_t fraction = 0;  // Fractional part (scaled)
uint32_t divisor = 0;  // Scaling factor
uint8_t counter = 17;  // Used when sending float characters
```

---

## Character Parsing

### `bool character(uint8_t c);`

Works similarly to integer R-code parsing:

* Digits continue accumulating into `integer`, just like basic R-code.
* A `.` character switches input to fractional mode.
* Fractional characters multiply the fractional part by the base and add the new digit.
* `-` at the end still negates the full value (integer + fraction).
* Any non-value character ends number parsing (user-assigned meaning).

---

## Value Retrieval

| Function                  | Description                                                   |
| ------------------------- | ------------------------------------------------------------- |
| `float getFraction()` | Returns `fraction / divisor`. If `divisor == 0`, returns `0`. |
| `float getFloat()`    | Returns the full number: `integer + getFraction()`.           |
| `int32_t getWhole()`      | Returns only the integer part of the value.                   |

---

## Setting Values

| Function | Description |
| - | - |
| `void setFloat(float v)` | Splits `v` into integer and fractional parts. Sets `divisor = 0x10000000`, `fraction = frac * divisor`, and `counter = 17`. |
| `void setFloat()` | Uses the already-stored `integer`, `fraction`, and `divisor`, and resets `counter = 17`. |
| `int32_t setFloatFrac(float v)` | Returns only the fractional integer representation of `v * 0x10000000` and resets `counter = 17`. |

---

## Float Output Formatting

Floating R-code converts a float into **17 characters in hexadecimal-style format**:

```
IIIIIIII.FFFFFFFS
```

* **8 hex-like digits** for integer part.
* `.` character.
* **7 hex-like digits** for fractional part.
* **Sign** (` ` for positive, `-` for negative).
* Characters use R-code hexadecimal character set (`a`=0, `p`=15).

| Function  | Description |
| - | - |
| `uint8_t getFloatHexCharacter()` | Returns the next character in the formatted float sequence. Decrements `counter` each call. |
| `bool allFloatCharactersSent()` | Returns `true` when all characters have been sent (`counter == 0`). |
| `uint8_t getFloatHexCharacter(int32_t inte, int32_t frac)` | Same as above but uses provided `inte` and `frac` values without touching namespace variables. |

---

## Integer-Specific Functions

These behave exactly like in basic R-code:

| Function | Description |
| - | - |
| `uint8_t getIntegerHexCharacter(int32_t i)` | Returns next integer hex character. |
| `uint8_t getIntegerHexCharacter()` | Same but uses internal `integer`. |
| `void setInteger()` | Prepares stored integer for output. |
| `void setInteger(int32_t v)` | Sets `integer = v` and resets `fraction = 0`, `divisor = 0`. |
| `bool allIntegerCharactersSent()` | Returns `true` when integer hex output is finished. |

---

## Compatibility

* All previous integer-only R-code functionality is preserved.
* Adding floating support only required including `floatrcode.h`.
* Existing code written for `rcode.h` will continue to work.

---

## Example: Reading Commands

```cpp
#include <iostream>
#include <cstdint>
#include <floatrcode.h>

void function(){
    std::cout << "Value accumulator: " << rcode::getFloat() << std::endl;
}

uint8_t chr = 0;
const uint8_t command[] = "R12.75-F";

uint8_t getCharacter(){ return command[chr++]; }
bool available(){ return chr < sizeof(command) - 1; }

int main(){
    while(available()){
        uint8_t c = getCharacter();
        if (!rcode::character(c))
            continue;
        if (c == 'F')
            function(); // Process value
    }
    return 0;
}
```
Output: `Value accumulator: -12.75`

---

## Example: Sending a command

```cpp
#include <iostream>
#include <cstdint>
#include <rcode.h>

float value = -45.125;

void send(uint8_t c){
    std::cout << (char)c;
}

int main(){
    send('R');               // Reset value
    rcode::setFloat(value);

    do {
        send(rcode::getFloatHexCharacter());
    } while (!rcode::allFloatCharactersSent());

    send('F');               // Function command
    return 0;
}
```
Output: `Raaaaaacn.caaaaaa-F`
