# sst
![example](.readme.gif)
Define two discrete signals -> get a plotted convolution of them.
# Installation
## Compile raylib
```
git clone https://github.com/raysan5/raylib.git raylib
cd raylib
mkdir build && cd build
cmake ..
make -j
DESTDIR=../raylib/ make install
mv ../raylib/usr/local/* ../raylib
cd ..
rmdir  raylib/usr/local/ raylib/usr/
mkdir -p $SSTPATH/raylib/include
mkdir $SSTPATH/raylib/lib
cp raylib/include/* $SSTPATH/raylib/include
cp raylib/lib/libraylib.a $SSTPATH/raylib/lib/
```
## Compile sst
If your distro has an old clang, use hipcc for the hip compiler instead.
```
cd $SSTPATH
make
```
## Run
```make test``` or ```./binary```
