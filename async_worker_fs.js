
function findFuncKeys(name) {
    return Object.keys(Lib).filter(k => k === name || k.startsWith(`${name}__`));
}

function deleteFuncKeys(name) {
    for (let k of findFuncKeys(name)) {
        delete Lib[k];
    }
}

function renameFuncKeys(name, newName) {
    for (let k of findFuncKeys(name)) {
        Lib[newName + k.slice(name.length)] = Lib[k];
        delete Lib[k];
    }
}
renameFuncKeys('__syscall_openat', '$worker_fs_openat')
renameFuncKeys('fd_read', '$worker_fd_read')
renameFuncKeys('__syscall_write', '$worker_fs_read')
renameFuncKeys('__syscall_stat64', '$worker_fs_stat');
renameFuncKeys('__syscall_faccessat', '$worker_fs_access');
renameFuncKeys('fd_seek', '$worker_fs_seek');
renameFuncKeys('fd_write', '$worker_fd_write');
Object.assign(Lib, {
    
    "$flush_proxy__proxy": "async",
    "$flush_proxy": function $flush_proxy(atomicIndex, operation, ){
        
    },
    $doWritev_patched: (stream, iov, iovcnt, offset) => {
    var ret = 0;
    for (var i = 0; i < iovcnt; i++) {
      var ptr = {{{ makeGetValue('iov', C_STRUCTS.iovec.iov_base, '*') }}};
      var len = {{{ makeGetValue('iov', C_STRUCTS.iovec.iov_len, '*') }}};
      iov += {{{ C_STRUCTS.iovec.__size__ }}};
      var curr = FS.write(stream, HEAP8, ptr, len, offset);
      if (curr < 0) return -1;
      ret += curr;
      if (curr < len) {
        // No more space to write.
        break;
      }
      if (typeof offset != 'undefined') {
        offset += curr;
      }
    }
    return ret;
    },
    "$flush_sync__deps": ["$flush_proxy"],
    "$flush_sync": function $flush_sync() {

        let PTY_atomicIndex = _malloc(4);

        HEAP32[PTY_atomicIndex >> 2] = -1;
        flush_proxy(PTY_atomicIndex);
        Atomics.wait(HEAP32, PTY_atomicIndex >> 2, -1);
        _free(PTY_atomicIndex);
    },
    
    "fd_write__deps": ["$worker_fd_write", '$flush_sync'],
    fd_write__postset: () => addAtExit('flush_NO_FILESYSTEM()'),
    "fd_write": function fd_write(fd, iov, iovcnt, pnum) {
        const FD_TAG_BIT = 1 << 30;

        function tagFd(fd) {
            return fd | FD_TAG_BIT;
        }

        function isTaggedFd(fd) {
            return (fd & FD_TAG_BIT) !== 0;
        }

        function untagFd(fd) {
            return fd & ~FD_TAG_BIT;
        }
        if (isTaggedFd(fd)) {
            let realFd = untagFd(fd);
            var stream = SYSCALLS.getStreamFromFD(realFd);
            var num = doWritev(stream, iov, iovcnt);

            {{{ makeSetValue('pnum', 0, 'num', SIZE_TYPE) }}};
            return 0;
        }
        return worker_fd_write(fd, iov, iovcnt, pnum);
    },
    "fd_seek__deps": ["$worker_fs_seek"],
    "fd_seek": function fd_seek(fd, offset, whence, newOffset) {
        const FD_TAG_BIT = 1 << 30;

        function tagFd(fd) {
            return fd | FD_TAG_BIT;
        }

        function isTaggedFd(fd) {
            return (fd & FD_TAG_BIT) !== 0;
        }

        function untagFd(fd) {
            return fd & ~FD_TAG_BIT;
        }
        if (isTaggedFd(fd)) {
            let realFd = untagFd(fd);
            offset = Number(offset);
            var stream = SYSCALLS.getStreamFromFD(realFd);
            FS.llseek(stream, offset, whence);
            {{{ makeSetValue('newOffset', '0', 'stream.position', 'i64') }}};
            if (stream.getdents && offset === 0 && whence === {{{ cDefs.SEEK_SET }}}) stream.getdents = null; // reset readdir state
return 0;
        }
return worker_fs_seek(fd, offset, whence, newOffset);
    },
fd_seek_i53abi: true,
    "__syscall_faccessat__deps": ["$worker_fs_access", "$flush_sync"],
        "__syscall_faccessat": function __syscall_faccessat(dirfd, path, amode, flags) {
            try {
                flush_proxy(2);

                if (strpath.startsWith('/boot/')) {
                    let n = FS.lookupPath(strpath, { follow: true });

                    if (!n.node) {
                        return -{{{ cDefs.ENOENT }}};
                    };

                };
                return 0;
        

            return worker_fs_access(dirfd, path, amode, flags);
        } catch (e) {
            return -e.errno;
        }
    },
"__syscall_stat64__deps": ["$worker_fs_stat"],
    "__syscall_stat64": function __syscall_stat64(path, buf) {
        let strpath = SYSCALLS.getStr(path);

        if (strpath.startsWith('/boot/')) {
            console.log('stat');

            return SYSCALLS.writeStat(buf, FS.stat(path));

        }
        return worker_fs_stat(path, buf);
    },
"fd_read__deps": ['$worker_fd_read', '$doReadv'],
    "fd_read": function fd_read(fd, iov, iovcnt, pnum) {
        const FD_TAG_BIT = 1 << 30;

        function tagFd(fd) {
            return fd | FD_TAG_BIT;
        }

        function isTaggedFd(fd) {
            return (fd & FD_TAG_BIT) !== 0;
        }

        function untagFd(fd) {
            return fd & ~FD_TAG_BIT;
        }
        if (isTaggedFd(fd)) {
            let realFd = untagFd(fd);
            let stream = SYSCALLS.getStreamFromFD(fd);
            let num = doReadv(stream, iov, iovcnt);
            {{{ makeSetValue('pnum', 0, 'num', SIZE_TYPE) }}};
        }
        return worker_fd_read(fd, iov, iovcnt, pnum);
    },
    "__syscall_openat__proxy": "sync",
"__syscall_openat__deps": ['$worker_fs_openat'],
    "__syscall_openat": function __syscall_openat(dirfd, path, flags, varargs) {
        // const FD_TAG_BIT = 1 << 30;

        // function tagFd(fd) {
        //     return fd | FD_TAG_BIT;
        // }

        // function isTaggedFd(fd) {
        //     return (fd & FD_TAG_BIT) !== 0;
        // }

        // function untagFd(fd) {
        //     return fd & ~FD_TAG_BIT;
        // }
        // const thePaht = UTF8ToString(path);
        // console.log(dirfd, thePaht, flags, varargs);

        // if (thePaht.startsWith("/boot/")) {
        //     let stream = FS.open(thePaht, flags, varargs ? syscallGetVarargI() : 0);
        //     let fd = stream.fd;
        //     return tagFd(fd);
        // }
        FS.stat()
        return worker_fs_openat(dirfd, path, flags, varargs);
    }
})
