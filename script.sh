docker build -t buildqemu - < Dockerfile
docker run -it --rm --name build-qemu-wasm -d -v .:$PWD buildqemu
ARCH=x86_64
EXTRA_CFLAGS="-O3 -Wno-error=unused-command-line-argument -matomics -mbulk-memory -DNDEBUG -DG_DISABLE_ASSERT -D_GNU_SOURCE -sASYNCIFY=1 -pthread" ;
E="--post-js=$PWD/pre.js --js-library=$PWD/async_worker_fs.js"
EXTRA_LD_FLAGS="-sPROXY_TO_PTHREAD=1 -sOFFSCREENCANVAS_SUPPORT=0 -sOFFSCREEN_FRAMEBUFFER=0 -sUSE_SDL=2 -sUSE_SDL_IMAGE=2 -sFORCE_FILESYSTEM -sALLOW_TABLE_GROWTH -sTOTAL_MEMORY=2300MB -sWASM_BIGINT -sMALLOC=mimalloc --js-library=/build/node_modules/xterm-pty/emscripten-pty.js -sEXPORT_ES6=1 -sASYNCIFY_IMPORTS=ffi_call_js  -sLIBRARY_DEBUG=0 "  
docker exec -it build-qemu-wasm embuilder build sdl2 sdl2_ttf sdl2_image 
docker exec -it build-qemu-wasm mkdir -p $PWD/build
if [ -n "$CLEAN" ]
then
    docker exec -w "$PWD/build" build-qemu-wasm rm qemu-system-$ARCH.js qemu-system-$ARCH.wasm
fi
if [ -n "$FRESH" ]
then
    docker exec -w "$PWD/build" -it build-qemu-wasm emconfigure $PWD/configure --static --target-list=$ARCH-softmmu --cpu=wasm32 --cross-prefix=   --enable-sdl  --without-default-features --enable-system --with-coroutine=fiber --enable-virtfs     --extra-cflags="$EXTRA_CFLAGS" --extra-cxxflags="$EXTRA_CFLAGS" --extra-ldflags="$EXTRA_LD_FLAGS -O3 -sEXPORTED_RUNTIME_METHODS=getTempRet0,setTempRet0,addFunction,removeFunction,TTY,FS" 
fi
docker exec -w "$PWD/build" -it build-qemu-wasm emmake make -j $(nproc) qemu-system-$ARCH.js
docker cp build-qemu-wasm:"$PWD"/build/qemu-system-$ARCH.js ./built/qemu-system-$ARCH.js
docker cp build-qemu-wasm:"$PWD"/build/qemu-system-$ARCH.wasm ./built/qemu-system-$ARCH.wasm
# docker cp build-qemu-wasm:/build/qemu-system-$ARCH.worker.js ./built/qemu-system-$ARCH.worker.js
esbuild --platform=browser --format=esm ./built/wrapper.ts > ./built/bundled.js
