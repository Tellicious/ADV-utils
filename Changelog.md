# Changelog

## v1.29.0

**New features:**
- `numMethods`:
  - Added `GaussNewton_Sens_Cal_9_Normal` / `GaussNewton_Sens_Cal_9_NormalStatic` normal-equations variants for Cholesky-based 9-parameter calibration
  - Added `GaussNewton_Sens_Cal_6_Normal` / `GaussNewton_Sens_Cal_6_NormalStatic` normal-equations variants for Cholesky-based 6-parameter calibration
- `matrix`:
  - Added `matrixInversed_SPD2x2` / `matrixInversed_SPD3x3` for closed-form symmetric positive-definite inverses

## v1.28.3

**Improvements:**
- Updated Codecov test results upload action

## v1.28.2

**Bugfix:**
- Added missing literals to `LPHashTable`
- Fixed constants definition in `basicMath` to avoid double promotion
- Updated VSCode settings

## v1.28.1

**Bugfix:**
- Extended `PID_reset` to clear also output value

## v1.28.0

**Improvements:**
- Enhanced `basicMath` macros with type-specific implementations

## v1.27.0

**New features:**
- `numMethods`:
  - Added `Cholesky` factorization for symmetric positive-definite matrices
  - Added `LinSolveCholesky` / `LinSolveCholeskyStatic` solvers for symmetric positive-definite linear systems
  - Added `QR_Householder` / `QR_HouseholderStatic` economy Householder QR factorization
  - Added `LinSolveQR` / `LinSolveQRStatic` least-squares linear solvers based on QR
- `quaternion`:
  - Added `quaternionToMatrix` to build the active rotation matrix (DCM) from a quaternion
  - Added `quaternionFromAxisAngle` to build a quaternion from a unit axis and rotation angle
- Other:
  - Added `fix16` module with add, subtract, multiply, divide, sqrt, abs and convert operations on Q16.16 fixed-point scalar 
  - Added `vector3f` module with add, subtract, scale, dot, norm, normalize and cross-product operations on 3-element vectors
  - Added `ADVUTILS_USE_ASSERT_ALWAYS` to keep `ADVUTILS_ASSERT` active in release builds, routed to the same handler as in debug
  - Added Doxygen documentation

**Improvements:**
- `matrix`:
  - Changed `matrixPseudoInv` / `matrixPseudoInvStatic` to use `LUP` linear solver to improve robustness
  - `matrixInversed`, `matrixInversed_rob`, `matrixInversed_SPD`, `matrixPseudoInv` and their `Static` twins now return `utilsStatus_t` instead of `void`, propagating the status of the underlying linear solver (existing call sites that ignore the return value are unaffected)
  - Refactored `matrix` and `numMethods` modules for improved maintenability
- `numMethods`:
  - Changed `GaussNewton_Sens_Cal_9` / `GaussNewton_Sens_Cal_6` / `GaussNewton_Sens_Cal_9Static` / `GaussNewton_Sens_Cal_6Static` to use `QR` linear solver to improve performance 
  - Float linear-algebra solvers now guard against non-finite (NaN/Inf) values: the `Cholesky`, `LU_Crout` and `LU_Cormen` factorizations (and their `Static` twins) reject non-finite pivots, and `LinSolveCholesky`, `LinSolveQR` and `QR_Householder` additionally validate their computed result/factors, returning `UTILS_STATUS_ERROR` instead of propagating NaN/Inf
  - `LinSolveLU`, `LinSolveLUP` and `LinSolveGauss` (and their `Static` twins) now return `utilsStatus_t` instead of `void`, reporting `UTILS_STATUS_ERROR` on a singular system or a non-finite (NaN/Inf) computed result; the underlying `LUP_Cormen` / `LUP_CormenStatic` factorizations additionally reject non-finite pivots
- Documented the assertion model (debug vs. release, override hooks and example handlers) in the Readme
  
## v1.26.1

**Bugfix:**
- Minor fixes for MISRA compliance
  
## v1.26.0 

**New features:**
- Added new function `matrixSymmetric` to make any square matrix symmetric
  
**Improvements:**
- Added comment to matrix functions that are safe if executed in place

## v1.25.0 

**New features:**
- Added new constants to `basicMath.h`, falling back to `math.h` constants when available

**Improvements:**
- Further improved compliance to MISRA guidelines
- Added cppcheck configuration file
- Minor formatting fix

**Bugfix:**
- Removed orphaned iterator type from `LPHashTable`

## v1.24.0 

**Improvements:**
- Added IIR leaky integrator to `IIRFilters.h`
- Added macro to check if timer is running to `timer.h`
- Minor refactor to IIR integrator comments

## v1.23.0 

**Improvements:**
- Improved accuracy of `fastInvSqrt`
- Improved `basicMath` fast math function tests


## v1.22.0 

**Improvements:**
- Further improved compliance to MISRA guidelines
- Added list of deviations to MISRA guidelines
- Aligned all iterators to `i`, `j`, `k` (from outer to inner loop)

## v1.21.0 

**Improvements:**
- Improved compliance to MISRA guidelines
  
## v1.20.0 

**New features:**
- Added `IS_BIT_NOT_SET_ALL` and `IS_BIT_NOT_SET_ANY` to `basicMath.h`

## v1.19.0

**Improvements:**
- Added selectable derivative term source to `PID` via `PID_setDerivativeMode`/`PID_getDerivativeMode`

## v1.18.1

**Improvements:**
- Converted `IIRFilter*Reset` to macro

## v1.18.0

**Improvements:**
- Added functions to set state variables for IIR filters

**Bugfix:**
- Removed CMocka from test target link libraries to avoid warning
  
## v1.17.8

**Improvements:**
- Added stack protector compiler flag

**Bugfix:**
- Minor fix to status badge in `Readme.md`

## v1.17.7

**Improvements:**
- Updated GitHub actions
- Updated submodules
  
**Bugfix:**
- Fixed a bug in `basicMath.h` and in its unit tests, as it was not being detected
  
## v1.17.6

**Improvements:**
- Updated GitHub actions
- Reduced `button_t` size
  
**Bugfix:**
- Fixed comment in `movingAvg.h`
- Removed unnecessary initial data assignement in `matrix.c`
- Added a static cast to `buttonGetStatus` to avoid compiler warnings
- Fixed CMake configuration to compile under Windows
- Fixed dependabot configuration
  
## v1.17.5

**Bugfix:**
- Minor fix to `hashFunctions.c`
  
## v1.17.4

**New features:**
- Added unit tests for `hashFunctions.c`

**Bugfix:**
- Minor fixes to CI actions
  
## v1.17.3

**New features:**
- Updated runTests action to upload also test results to Codecov

**Improvements:**
- Changed test groups naming

## v1.17.2

**New features:**
- Updated runTests action to upload coverage results to Codecov

**Improvements:**
- Changed `timer` object to improve behavior on wrap-around and extended unit-tests to include all branches
- Removed unnecessary check from `LKHashTable`
- Extended `button` unit-tests coverage

**Bugfix:**
- Minor fix to `button.h`

## v1.17.1

**Bugfix:**
- Moved `LKHashTable` and `LPHashTable` configurable parameters to source file
  
## v1.17.0

**New features:**
- Added some configurable parameters (via defines) to `list`, `LKHashTable`, `LPHashTable`, `movingAvg` and `queue`
- Added `queuePopBackArr` function to `queue`
  
**Improvements:**
- Improved performance of `LPHashTable` by removing unnecessary memory releases / allocations
- Extended unit tests coverage to 100% for all objects
  
**Bugfix:**
- Fixed several bugs in `LPHashTable` that were causing relevant functional errors
- Fixed a few bugs in `LKHashTable` that were causing memory leaks in some conditions
- Minor bugfix to `matrixDet` and `matrixDetStatic`
- Minor bugfix to `quaternionToEuler`
- Minor bugfix to `numMethods`
- Other minor improvements and bugfixes

## v1.16.0

**Improvements:**
- Major change to `PID_calcBackCalc` to align output with Simulink PID block
- Optimized PID calculation functions to remove 2 unnecessary struct members
- Changed many inline functions to defines in `PID.h`
- Extended PID unit tests to validate also set, get and reset functions

## v1.15.0

**New features:**
- Added function to delete event object
- Added functions to delete hash-table objects
- Added unit tests for all functions

**Improvements:**
- Improved `timer.c` function to detect multiple events
- Added asserts to check input parameters correctness in `IIRFilters.c`
- Changed `fastSqrt` and `fastInvSqrt` to return `NaN` if a negative value is given as input
- Minor change to `PID_calcAeroClamp` to fully stop integration when saturation is reached
- Minor improvement to `PID_calcBackCalc`
- Changed return type of `eventInit`
- Minor change in LPHashTable resizing logic
- Added some more asserts to check input parameters to `matrix.c`

**Bugfix:**
- Fixed a bug causing an endless loop on certain conditions on `lpHashTableGet`
- Removed useless and not working iterator from `LPHashTable`
- Bugfix on `BIT_TOGGLE`, `BIT_TOGGLE_IN_PLACE`, `MAX` and `MIN` macros
- Major bugfix on `PID_calcIntegralClamp`
- Bugfix on `listInsert`
- Minor bugfix on `matrixInversedStatic_rob`
- Minor bugfix to `numMethods.h`
- Minor bugfix on `event.h`
- Fixed descriptions in some headers

## v1.14.0

**New features:**
- Added callback-based event manager in `event.h/.c`

**Improvements:**
- Added check on correct memory allocation using `ADVUTILS_ASSERT`

## v1.13.0

**New features:**
- Added `DARE` and `DAREStatic` functions to `numMethods` to solve discrete-time algebraic Riccati equation

**Bugfix:**
- Minor formatting fix

## v1.12.0

**Improvements:**
- Added band-pass and band-stop filter coefficients calculation to `IIRFilters.c` to simplify initialization

**Bugfix:**
- Fixed minor bug in `IIRFilters.c`

## v1.11.1

**Improvements:**
- Added assertions to `matrix.c` and `numMethods.c`

## v1.11.0

**New features:**
- Added low-pass and high-pass filter coefficients calculation to `IIRFilters.c` to simplify initialization

**Improvements:**
- Moved faster math functions macros to `basicMath.h`

## v1.10.1

**Improvements:**
- Changed `quaternion.c` to give the user the possiblity to choose whether to use fast or standard math functions through the addition of `USE_FAST_MATH` to compile definitions

## v1.10.0

**New features:**
- Added bitwise operations macros to `basicMath`
- Added `fastSin` and `fastCos` to `basicMath`

## v1.9.1

**Bugfix:**
- Fixed typo in `CMakeLists.txt`

## v1.9.0

### Contains breaking change on memory management. `ADVUTILS_USE_STATIC_ALLOCATION` and/or `ADVUTILS_USE_DYNAMIC_ALLOCATION` must be defined by user

**New features:**
- Added `*Static` variant of multiple functions with static memory management
- Added possibility of setting static and/or dynamic memory management for ADVUtils library via definition of `ADVUTILS_USE_STATIC_ALLOCATION` and `ADVUTILS_USE_DYNAMIC_ALLOCATION`. At least one of the two must be defined by the user
- Added possibility of using FreeRTOS-specific dynamic memory management functions with `set(ADVUtils_DYN_MEM_MGMT "USE_FREERTOS" CACHE STRING "" FORCE)` in CMake

## v1.8.1

**Bugfix:**
- Initialized some variables in `GaussNewton_Sens_Cal` to avoid a `-Wmaybe-uninitialized` warning

## v1.8.0

**New features:**
- `GaussNewton_Sens_Cal` can now calculate automatically both sphere radius and starting conditions, that are no longer needed as input parameters
- `GaussNewton_Sens_Cal` returns now an error if `NaN` is detected

## v1.7.2

**Improvements:**
- Changed return status of `GaussNewton_Sens_Cal` so that now it returns `UTILS_STATUS_TIMEOUT` when the maximum number of iterations is reached

## v1.7.1

**Improvements:**
- Improved robustness of `quaternionNorm`, including check on infinite and nan

## v1.7.0

**New features:**
- Added `CMakeLists.txt`

**Improvements:**
- Fixed some typos

## v1.6.0

**New features:**
- Added `utilsStatus_t` to commonTypes.h

**Breaking changes:**
- Updated all libraries to use `utilsStatus_t` instead of their own status enum

**Improvements:**
- Minor formatting changes

## v1.5.0

**New features:**
- Added commonTypes.h containing common typedefs (`axis3f_t`)

**Breaking changes:**
- Updated quaternion object to use commonTypes.h

## v1.4.0

**Improvements:**
- Added reset functions to IIRFilters

## v1.3.0

**New features:**
- Added IIR filter objects (generic, derivative and integrator)

**Improvements:**
- Fixed snippets
- Renamed a few variables inside PID object

## v1.2.0

**Improvements:**
- Added deadband macro to basicMath and minor changes

## v1.1.1

**Improvements:**
- Reformatted entire code

## v1.1.0

### Contains breaking change on button initialization function

**New features:**
- Added possibility to create a pulse-detection button via `BUTTON_TYPE_PULSATING`
- Added new very-long press detection
- Added buttonGetStatus to return debounced button status

**Improvements:**
- button resetTicks are now defined during initialization and no longer a macro
- Reduced button_t memory footprint by using bitfields and by using smaller types
- Minor typo correction on LKHashTable and LPHashTable

## v1.0.0

- Initial release