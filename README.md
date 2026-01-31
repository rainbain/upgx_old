# upGX
upGX is a low form factor embedded GPU for SoC use.

#### Windows on ARM MSYS Clang Issue
If your compiling the verification tools using MSYS + Clang + Windows on ARM.
Make does not work, ninja acts weird. Use the following:
```
cmake .. -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
```