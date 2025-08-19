#include "qapi/qmp/qdict.h"
#include "qemu/osdep.h"
#include "block/aio.h"

#include "qemu/error-report.h"
#include <emscripten/em_asm.h>
#include <emscripten/em_macros.h>
#include <emscripten/proxying.h>
#include <glib.h>
#include "block/block-common.h"
#include "block/block_int.h"
#include "emscripten.h"
#include "qemu/queue.h"
#include "qemu/typedefs.h"
#include "qemu/osdep.h"
#include "qapi/error.h"
#include "qemu/error-report.h"
#include "qemu/module.h"
#include "qemu/option.h"
#include "block/block-io.h"
#include "block/block_int.h"
#include "qapi/qmp/qdict.h"
#include "qapi/qmp/qstring.h"
#include "crypto/secret.h"
#include <emscripten/threading.h>
#define BLOCK_STATE_OK 0
#define BLOCK_STATE_PENDING 1
#define BLOCK_SIZE 4096
#define MAX_BLOCKS ((16 * 1024 * 1024)/BLOCK_SIZE)
typedef struct BlockState {
   uint8_t state;
   int64_t offset;
   uint8_t* heldMemory;
   
} BlockState;
typedef struct WasmCacheState {
    GHashTable* offsetToBlock;
    GQueue* queue;
    
} WasmCacheState;
typedef struct WasmAIOCB {
    BlockAIOCB common;
} WasmAIOCB;
typedef struct BDRVWasmState {
    WasmCacheState* state;
    char* filename;
} BDRVWasmState;
const char* filename_str = "filename";
EMSCRIPTEN_KEEPALIVE
static int wasm_read_cb(WasmAIOCB* opaque, int ret) {

}

// class ChunkManager {
//     /** @type {Uint8Array[]} */ chunks = []
//     /** @type {Uint8Array[]} */ offsetOrders = []


//     /** @type {Blob} */ blob


//     /**
//      * 
//      * @param {Blob} blob 
//      */
//     constructor(blob) {
//         this.blob = blob
//         this.freSync = new FileReader();
//     }
struct MainThreadFetchParams {
    BDRVWasmState* wasmState;
    BlockState* bstate;
    int64_t offset;  
};

EMSCRIPTEN_KEEPALIVE
void main_thread_fetch_done(em_proxying_ctx* ctx, struct MainThreadFetchParams* params) {
    g_free(params);

emscripten_proxy_finish(ctx);
}

void main_thread_fetch(em_proxying_ctx* ctx, void* params) {
    struct MainThreadFetchParams* fetchParams = (struct MainThreadFetchParams*) params;
    
    EM_ASM({
        let proxying_context_ptr = $0;
        let heldMemory = $1;
        let filename_str = $2;
        let file_offset = $3;
        let length = $4;
        let params = $5;
        let uuid = UTF8ToString(filename_str);
        let blob = Module['blobRegistry'][uuid];
        if (blob instanceof Blob) {
            function withArrayBuffer(arrayBuffer) {
                let toCopy = new Uint8Array(arrayBuffer);
                HEAPU8.set(toCopy, heldMemory);
                _main_thread_fetch_done(proxying_context_ptr, params);
            }
            blob.slice(Number(file_offset) * length, Number(file_offset) * length + length).arrayBuffer().then(withArrayBuffer);
        }
    },ctx,
     fetchParams->bstate->heldMemory,
     fetchParams->wasmState->filename,
      fetchParams->offset,
       BLOCK_SIZE, fetchParams);
}
void *wasm_fetch_chunk_for_block (BDRVWasmState* state, BlockState* opaque, int64_t offset) {
    struct MainThreadFetchParams params = {
        .wasmState = state,
        .bstate = opaque,
        .offset = offset
    };
 emscripten_proxy_sync_with_ctx(emscripten_proxy_get_system_queue(),emscripten_main_runtime_thread_id(), main_thread_fetch, &params);
}
//     async fetchChunk(chunk) {
//         let { blob, chunks } = this;

//         if (chunks[chunk]) {
//             return chunks[chunk];
//         }
//         if (chunks.length > MAX_CHUNKS) {
//             delete this.chunks[this.offsetOrders.shift()];

//         }
//         let slice = blob.slice(chunk * kChunkSize, chunk * kChunkSize + kChunkSize);

//         this.chunks[chunk] = new Uint8Array(await slice.arrayBuffer());
//         if (this.chunks[chunk].length < kChunkSize) {
//             let toFill =  new Uint8Array(kChunkSize);
//             toFill.set(this.chunks[chunk], 0);
//             this.chunks[chunk] = toFill;
//         }
//         this.offsetOrders.push(chunk);
//         return chunks[chunk];
//     }
//     /**
//      * 
//      * @param {number} pos 
//      * @param {number} len 
//      * @param {Uint8Array} buffer 
//      */
//     async read(pos, len, buffer) {
//         let startChunk = Math.floor(pos / kChunkSize);
//         let toCopy = len;
//         let bufferPosition = 0;

//         // Handle first unaligned chunk
//         const offsetInChunk = pos % kChunkSize;
//         if (offsetInChunk !== 0) {
//             const availableInChunk = kChunkSize - offsetInChunk;
//             const sizeToCopy = Math.min(availableInChunk, toCopy);
//             const chunk = await this.fetchChunk(startChunk);
//             buffer.set(chunk.subarray(offsetInChunk, offsetInChunk + sizeToCopy), bufferPosition);
//             toCopy -= sizeToCopy;
//             bufferPosition += sizeToCopy;
//             startChunk++;
//         }

//         // Copy full aligned chunks
//         while (toCopy >= kChunkSize) {
//             const chunk = await this.fetchChunk(startChunk);
//             buffer.set(chunk, bufferPosition);
//             toCopy -= kChunkSize;
//             bufferPosition += kChunkSize;
//             startChunk++;
//         }

//         // Copy final partial chunk, if any
//         if (toCopy > 0) {
//             const chunk = await this.fetchChunk(startChunk);
//             buffer.set(chunk.subarray(0, toCopy), bufferPosition);
//         }

//         return len;
//     }

//     async write(pos, buffer) {
//         let startChunk = Math.floor(pos / kChunkSize);
//         let toCopy = buffer.length;
//         let srcPosition = 0;

//         if (pos % kChunkSize !== 0) {
//             let a = await this.fetchChunk(startChunk);
//             let sizeToCp = Math.min(kChunkSize - (pos % kChunkSize), buffer.length);
//             a.set(buffer.subarray(0, sizeToCp), pos % kChunkSize);
//             toCopy -= sizeToCp;
//             srcPosition += sizeToCp;
//             startChunk++;
//         };

//         for (; toCopy >= kChunkSize; toCopy -= kChunkSize, startChunk++, srcPosition += kChunkSize) {
//             let f = await this.fetchChunk(startChunk);
//             f.set(buffer.subarray(srcPosition, srcPosition + kChunkSize), 0);
//         };
//         if (toCopy > 0) {
//            ( await this.fetchChunk(startChunk)).set(
//                 buffer.subarray(srcPosition, srcPosition + toCopy),
//                 0
//             );
//         };
//         return buffer.length;
//     }

//     close() {
//         console.log("close?");
//     }
// }


static void wasm_free_block(void* ptr) {
    BlockState* s = (BlockState*) ptr;

    free(s->heldMemory);
    free(s);
}
static void* wasm_fetch_block(BDRVWasmState* state, WasmCacheState* cs, int64_t offset) {
int num_elements = g_hash_table_size(cs->offsetToBlock);
if (num_elements >= MAX_BLOCKS) {
    // evict and store in js
    int64_t evictedOffset = *(int64_t*)g_queue_pop_head(cs->queue);
    BlockState* value = g_hash_table_lookup(cs->offsetToBlock, &evictedOffset);
    // Dispose block to javascript
    MAIN_THREAD_EM_ASM({
        let evictedOffset = $0;
        let heldMemoryPtr = $1;
        let heldMemoryLength = $2;
        let filenameStringPtr = $3;
        let filename = UTF8ToString(filenameStringPtr);
        Module['blobMemory'] = Module['blobMemory'] ?? {};
        let dat = Module['blobMemory'][filename];
        let underlying = HEAPU8.slice(heldMemoryPtr, heldMemoryPtr + heldMemoryLength);
        Module['blobMemory']
    }, evictedOffset,value->heldMemory, BLOCK_SIZE ,state->filename);
    // Remove entry from hash table to free underlying block
    g_hash_table_remove(cs->offsetToBlock, &evictedOffset);
    
}
if (!g_hash_table_lookup_extended(cs->offsetToBlock, &offset, NULL, NULL)) {
    // key not found
    BlockState* block_state = g_new0(BlockState,1);

    block_state->heldMemory = (uint8_t*) malloc(BLOCK_SIZE);
    block_state->offset = offset;
    block_state->state = BLOCK_STATE_PENDING;

    int64_t* offPtr = g_new0(int64_t, 1);
    *offPtr = offset;
    g_hash_table_insert(cs->offsetToBlock, offPtr, block_state);
    int64_t* offPtrQueue = g_new0(int64_t, 1);
*offPtrQueue = offset;
g_queue_push_tail(cs->queue, offPtrQueue);
wasm_fetch_chunk_for_block(state, block_state, offset);
}else {
    BlockState* bstate = g_hash_table_lookup(cs->offsetToBlock,&offset);
    return bstate->heldMemory;
};
}
// TODO: Integrate LRU eviction in wasm_write_base
// - Before writing, check if g_hash_table_size(cs->offsetToBlock) >= MAX_BLOCKS
// - If so, evict least recently used chunk from cs->queue
// - Copy evicted chunk to JS via Uint8Array.subarray(...).slice()
// - Remove evicted chunk from hash table and free WASM memory

// TODO: Enhance wasm_fetch_block for three cases
// 1. Chunk in WASM memory → return pointer
// 2. Chunk evicted but present in JS blobRegistry → copy back to WASM, update LRU, return pointer
// 3. Chunk never created → allocate new WASM memory, zero-fill if needed, add to hash table and LRU queue

// TODO: Implement snapshot / overlay function
// - Iterate all chunks in WASM memory and blobRegistry
// - Merge them into a single Blob for persistence (no need for dirty tracking)
// Merge blobs by iterating over hash table and output...
// TODO: Test sequential and random access
// - Ensure reads/writes correctly handle aligned and unaligned offsets
// - Confirm eviction and reload from JS works as expected
// - Validate that snapshot matches expected disk contents


static int wasm_read_base(BDRVWasmState* wasmState, WasmCacheState* cs, int64_t offset, int64_t len, void* dest) {
    int32_t written = 0;
    
    // copy memory to chunk
    int64_t toCopy = len;
    int64_t activeChunk = (offset/BLOCK_SIZE);
    void* activeChunkPtr = wasm_fetch_block(wasmState, cs, activeChunk);

    if (offset % BLOCK_SIZE != 0) {
        // get position in chunk
        int64_t positionInChunk = offset % BLOCK_SIZE;
        // get size needed to align to chunk 
        // not aligned, get it aligned
        int64_t sizeNeeded = BLOCK_SIZE - positionInChunk;
        sizeNeeded = MIN(sizeNeeded, toCopy);
        memcpy((char*)dest + written, (char*)(activeChunkPtr) + positionInChunk, sizeNeeded);

        written += sizeNeeded;
        toCopy -= sizeNeeded;
        activeChunk++;
    }
    // aligned now!! yay!!!

    while (toCopy >= BLOCK_SIZE) {
       activeChunkPtr =  wasm_fetch_block(wasmState, cs, activeChunk);

       memcpy((char*)dest + written, activeChunkPtr, BLOCK_SIZE);
       toCopy -= BLOCK_SIZE;
       written += BLOCK_SIZE;
        activeChunk++;

    }

    if (toCopy > 0) {
        // end is unaligned
       activeChunkPtr =  wasm_fetch_block(wasmState, cs, activeChunk);
        memcpy((char*)dest + written, activeChunkPtr, toCopy);
        written += toCopy;

        toCopy = 0; // 0

    }
    assert(written == len);
    return written;

    
}
static int wasm_write_base(BDRVWasmState* wasmState, WasmCacheState* cs, int64_t offset, int64_t len, void* src) {
    int32_t written = 0;
    int64_t toCopy = len;
    int64_t activeChunk = (offset / BLOCK_SIZE);
    void* activeChunkPtr = wasm_fetch_block(wasmState, cs, activeChunk);

    // Handle first unaligned chunk
    if (offset % BLOCK_SIZE != 0) {
        int64_t positionInChunk = offset % BLOCK_SIZE;
        int64_t sizeNeeded = BLOCK_SIZE - positionInChunk;
        if (sizeNeeded > toCopy) sizeNeeded = toCopy;

        memcpy((char*)activeChunkPtr + positionInChunk, (char*)src + written, sizeNeeded);
        written += sizeNeeded;
        toCopy -= sizeNeeded;
        activeChunk++; // move to next chunk
    }

    // Copy full aligned chunks
    while (toCopy >= BLOCK_SIZE) {
        activeChunkPtr = wasm_fetch_block(wasmState, cs, activeChunk);
        memcpy(activeChunkPtr, (char*)src + written, BLOCK_SIZE);
        written += BLOCK_SIZE;
        toCopy -= BLOCK_SIZE;
        activeChunk++;
    }

    // Copy final partial chunk
    if (toCopy > 0) {
        activeChunkPtr = wasm_fetch_block(wasmState, cs, activeChunk);
        memcpy(activeChunkPtr, (char*)src + written, toCopy);
        written += toCopy;
    }

    assert(written == len);
    return written;
}

static int wasm_readv(BDRVWasmState* wasmState, WasmCacheState* cs, WasmAIOCB* aiocb, int64_t offset, int64_t bytes, QEMUIOVector* qiov) {
    int64_t written = 0;
    
    for (int i = 0; i < qiov->niov; i++) {
        struct iovec* id = &qiov->iov[i];

        int64_t realOffset = written + offset;
        wasm_read_base(wasmState, cs, realOffset, id->iov_len, id->iov_base);
        
        written+=id->iov_len;
    };
}
static int wasm_writev(BDRVWasmState* wasmState, WasmCacheState* cs, WasmAIOCB* aiocb, int64_t offset, int64_t bytes, QEMUIOVector* qiov) {
    int64_t written = 0;
    
    for (int i = 0; i < qiov->niov; i++) {
        struct iovec* id = &qiov->iov[i];

        int64_t realOffset = written + offset;
        wasm_read_base(wasmState, cs, realOffset, id->iov_len, id->iov_base);
        
        written+=id->iov_len;
    }
    
}
static int  wasm_drv_open(
        BlockDriverState *bs, QDict *options, int flags, Error **errp) {
        BDRVWasmState* st = (BDRVWasmState*) bs->opaque;
        
        st->state = g_new0(WasmCacheState, 1);
        st->state->queue = g_queue_new();
        st->filename = strdup(qdict_get_str(options, filename_str));
        st->state->offsetToBlock = g_hash_table_new_full(g_int64_hash, g_int64_equal, g_free, wasm_free_block);
    return 0;

};
static const AIOCBInfo wasm_aiocb_info = {
    .aiocb_size = sizeof(WasmAIOCB)
};
static BlockAIOCB *  wasm_driver_read(BlockDriverState *bs,
        int64_t offset, int64_t bytes, QEMUIOVector *qiov,
        BdrvRequestFlags flags, BlockCompletionFunc *cb, void *opaque) {
    BlockAIOCB* aiocb =qemu_aio_get(&wasm_aiocb_info, bs, cb, opaque);
    WasmAIOCB* waiocb = (BlockAIOCB*) aiocb;
    BDRVWasmState* state = (BDRVWasmState*)(bs->opaque);
    wasm_readv(state, state->state, waiocb, offset, bytes, qiov);
    aiocb->cb(opaque, 0);
    return NULL;
        
};
void wasm_parse_filename(const char *filename, QDict *options,
                                Error **errp) 
{
    bdrv_parse_filename_strip_prefix(filename, "wasm:", options);
};
static BlockDriver wasm_driver = {
    .protocol_name= "wasm",
    .format_name = "wasm",
    .bdrv_aio_preadv = wasm_driver_read,
    .bdrv_parse_filename = wasm_parse_filename,
    .bdrv_needs_filename = true,
    .instance_size = sizeof(BDRVWasmState),
    .bdrv_file_open = wasm_drv_open,
    
};

static void wasm_file_init(void) {
    bdrv_register(&wasm_driver);
}

block_init(wasm_file_init);
