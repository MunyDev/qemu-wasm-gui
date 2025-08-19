let d = /** @type {EmscriptenModule}*/ (Module)
// Override worker creation


d.preRun = d.preRun ?? [];
const kChunkSize = 4096;
const MAX_CHUNKS = (16 * 1024 * 1024) / kChunkSize; // 16 megabytes snapshots

class ChunkManager {
    /** @type {Uint8Array[]} */ chunks = []
    /** @type {Uint8Array[]} */ offsetOrders = []


    /** @type {Blob} */ blob


    /**
     * 
     * @param {Blob} blob 
     */
    constructor(blob) {
        this.blob = blob
        this.freSync = new FileReader();
    }
    async fetchChunk(chunk) {
        let { blob, chunks } = this;

        if (chunks[chunk]) {
            return chunks[chunk];
        }
        if (chunks.length > MAX_CHUNKS) {
            delete this.chunks[this.offsetOrders.shift()];

        }
        let slice = blob.slice(chunk * kChunkSize, chunk * kChunkSize + kChunkSize);

        this.chunks[chunk] = new Uint8Array(await slice.arrayBuffer());
        if (this.chunks[chunk].length < kChunkSize) {
            let toFill =  new Uint8Array(kChunkSize);
            toFill.set(this.chunks[chunk], 0);
            this.chunks[chunk] = toFill;
        }
        this.offsetOrders.push(chunk);
        return chunks[chunk];
    }
    /**
     * 
     * @param {number} pos 
     * @param {number} len 
     * @param {Uint8Array} buffer 
     */
    async read(pos, len, buffer) {
        let startChunk = Math.floor(pos / kChunkSize);
        let toCopy = len;
        let bufferPosition = 0;

        // Handle first unaligned chunk
        const offsetInChunk = pos % kChunkSize;
        if (offsetInChunk !== 0) {
            const availableInChunk = kChunkSize - offsetInChunk;
            const sizeToCopy = Math.min(availableInChunk, toCopy);
            const chunk = await this.fetchChunk(startChunk);
            buffer.set(chunk.subarray(offsetInChunk, offsetInChunk + sizeToCopy), bufferPosition);
            toCopy -= sizeToCopy;
            bufferPosition += sizeToCopy;
            startChunk++;
        }

        // Copy full aligned chunks
        while (toCopy >= kChunkSize) {
            const chunk = await this.fetchChunk(startChunk);
            buffer.set(chunk, bufferPosition);
            toCopy -= kChunkSize;
            bufferPosition += kChunkSize;
            startChunk++;
        }

        // Copy final partial chunk, if any
        if (toCopy > 0) {
            const chunk = await this.fetchChunk(startChunk);
            buffer.set(chunk.subarray(0, toCopy), bufferPosition);
        }

        return len;
    }

    async write(pos, buffer) {
        let startChunk = Math.floor(pos / kChunkSize);
        let toCopy = buffer.length;
        let srcPosition = 0;

        if (pos % kChunkSize !== 0) {
            let a = await this.fetchChunk(startChunk);
            let sizeToCp = Math.min(kChunkSize - (pos % kChunkSize), buffer.length);
            a.set(buffer.subarray(0, sizeToCp), pos % kChunkSize);
            toCopy -= sizeToCp;
            srcPosition += sizeToCp;
            startChunk++;
        };

        for (; toCopy >= kChunkSize; toCopy -= kChunkSize, startChunk++, srcPosition += kChunkSize) {
            let f = await this.fetchChunk(startChunk);
            f.set(buffer.subarray(srcPosition, srcPosition + kChunkSize), 0);
        };
        if (toCopy > 0) {
           ( await this.fetchChunk(startChunk)).set(
                buffer.subarray(srcPosition, srcPosition + toCopy),
                0
            );
        };
        return buffer.length;
    }

    close() {
        console.log("close?");
    }
}
class DeviceChunkManager {
    constructor(chunkManagerPipe) {

    }
}
if (typeof window === 'undefined') {
    FS.mkdir('/boot');
    let mdev = FS.makedev(8, 1);
    let cm = new ChunkManager(new Blob(["test"]))
    FS.registerDevice(mdev, {
        close(stream) {
            cm.close();
        },
        llseek(stream, offset, whence) {
            console.log("in worker seek");
            let position = offset;
            if (whence === 2) {
                position += cm.blob.size;
            }
            if (whence == 1) {
                position += stream.position;
            }
            else {
// whence is 0
            }
            return position
        },
        open(stream) {
            
        },
        read(stream, buffer, offset, length, position) {
            console.log("in worker read");

            Atomics.wr
        },
        write(stream, buffer, offset, length, position) {
            return cm.write(position, buffer.subarray(offset, offset + length));
        }
        
    });
    FS.mkdev("/boot/sdf",0o777,mdev);
} else {
    let blob = /** @type {{name: String, blob: Blob}|File}[]} */ (Module['blobs']);

}
