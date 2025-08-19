
  var Module = typeof Module != 'undefined' ? Module : {};

  Module['expectedDataFileDownloads'] ??= 0;
  Module['expectedDataFileDownloads']++;
  (() => {
    // Do not attempt to redownload the virtual filesystem data when in a pthread or a Wasm Worker context.
    var isPthread = typeof ENVIRONMENT_IS_PTHREAD != 'undefined' && ENVIRONMENT_IS_PTHREAD;
    var isWasmWorker = typeof ENVIRONMENT_IS_WASM_WORKER != 'undefined' && ENVIRONMENT_IS_WASM_WORKER;
    if (isPthread || isWasmWorker) return;
    var isNode = typeof process === 'object' && typeof process.versions === 'object' && typeof process.versions.node === 'string';
    function loadPackage(metadata) {

      var PACKAGE_PATH = '';
      if (typeof window === 'object') {
        PACKAGE_PATH = window['encodeURIComponent'](window.location.pathname.substring(0, window.location.pathname.lastIndexOf('/')) + '/');
      } else if (typeof process === 'undefined' && typeof location !== 'undefined') {
        // web worker
        PACKAGE_PATH = encodeURIComponent(location.pathname.substring(0, location.pathname.lastIndexOf('/')) + '/');
      }
      var PACKAGE_NAME = 'pack.data';
      var REMOTE_PACKAGE_BASE = 'pack.data';
      var REMOTE_PACKAGE_NAME = Module['locateFile'] ? Module['locateFile'](REMOTE_PACKAGE_BASE, '') : REMOTE_PACKAGE_BASE;
var REMOTE_PACKAGE_SIZE = metadata['remote_package_size'];

      function fetchRemotePackage(packageName, packageSize, callback, errback) {
        if (isNode) {
          require('fs').readFile(packageName, (err, contents) => {
            if (err) {
              errback(err);
            } else {
              callback(contents.buffer);
            }
          });
          return;
        }
        Module['dataFileDownloads'] ??= {};
        fetch(packageName)
          .catch((cause) => Promise.reject(new Error(`Network Error: ${packageName}`, {cause}))) // If fetch fails, rewrite the error to include the failing URL & the cause.
          .then((response) => {
            if (!response.ok) {
              return Promise.reject(new Error(`${response.status}: ${response.url}`));
            }

            if (!response.body && response.arrayBuffer) { // If we're using the polyfill, readers won't be available...
              return response.arrayBuffer().then(callback);
            }

            const reader = response.body.getReader();
            const iterate = () => reader.read().then(handleChunk).catch((cause) => {
              return Promise.reject(new Error(`Unexpected error while handling : ${response.url} ${cause}`, {cause}));
            });

            const chunks = [];
            const headers = response.headers;
            const total = Number(headers.get('Content-Length') ?? packageSize);
            let loaded = 0;

            const handleChunk = ({done, value}) => {
              if (!done) {
                chunks.push(value);
                loaded += value.length;
                Module['dataFileDownloads'][packageName] = {loaded, total};

                let totalLoaded = 0;
                let totalSize = 0;

                for (const download of Object.values(Module['dataFileDownloads'])) {
                  totalLoaded += download.loaded;
                  totalSize += download.total;
                }

                Module['setStatus']?.(`Downloading data... (${totalLoaded}/${totalSize})`);
                return iterate();
              } else {
                const packageData = new Uint8Array(chunks.map((c) => c.length).reduce((a, b) => a + b, 0));
                let offset = 0;
                for (const chunk of chunks) {
                  packageData.set(chunk, offset);
                  offset += chunk.length;
                }
                callback(packageData.buffer);
              }
            };

            Module['setStatus']?.('Downloading data...');
            return iterate();
          });
      };

      function handleError(error) {
        console.error('package error:', error);
      };

      var fetchedCallback = null;
      var fetched = Module['getPreloadedPackage'] ? Module['getPreloadedPackage'](REMOTE_PACKAGE_NAME, REMOTE_PACKAGE_SIZE) : null;

      if (!fetched) fetchRemotePackage(REMOTE_PACKAGE_NAME, REMOTE_PACKAGE_SIZE, (data) => {
        if (fetchedCallback) {
          fetchedCallback(data);
          fetchedCallback = null;
        } else {
          fetched = data;
        }
      }, handleError);

    function runWithFS(Module) {

      function assert(check, msg) {
        if (!check) throw msg + new Error().stack;
      }
Module['FS_createPath']("/", "pc-bios", true, true);
Module['FS_createPath']("/pc-bios", "descriptors", true, true);
Module['FS_createPath']("/pc-bios", "keymaps", true, true);
Module['FS_createPath']("/pc-bios", "optionrom", true, true);
Module['FS_createPath']("/pc-bios", "s390-ccw", true, true);
Module['FS_createPath']("/pc-bios", "vof", true, true);

      /** @constructor */
      function DataRequest(start, end, audio) {
        this.start = start;
        this.end = end;
        this.audio = audio;
      }
      DataRequest.prototype = {
        requests: {},
        open: function(mode, name) {
          this.name = name;
          this.requests[name] = this;
          Module['addRunDependency'](`fp ${this.name}`);
        },
        send: function() {},
        onload: function() {
          var byteArray = this.byteArray.subarray(this.start, this.end);
          this.finish(byteArray);
        },
        finish: function(byteArray) {
          var that = this;
          // canOwn this data in the filesystem, it is a slide into the heap that will never change
          Module['FS_createDataFile'](this.name, null, byteArray, true, true, true);
          Module['removeRunDependency'](`fp ${that.name}`);
          this.requests[this.name] = null;
        }
      };

      var files = metadata['files'];
      for (var i = 0; i < files.length; ++i) {
        new DataRequest(files[i]['start'], files[i]['end'], files[i]['audio'] || 0).open('GET', files[i]['filename']);
      }

      function processPackageData(arrayBuffer) {
        assert(arrayBuffer, 'Loading data file failed.');
        assert(arrayBuffer.constructor.name === ArrayBuffer.name, 'bad input to processPackageData');
        var byteArray = new Uint8Array(arrayBuffer);
        var curr;
        // Reuse the bytearray from the XHR as the source for file reads.
          DataRequest.prototype.byteArray = byteArray;
          var files = metadata['files'];
          for (var i = 0; i < files.length; ++i) {
            DataRequest.prototype.requests[files[i].filename].onload();
          }          Module['removeRunDependency']('datafile_pack.data');

      };
      Module['addRunDependency']('datafile_pack.data');

      Module['preloadResults'] ??= {};

      Module['preloadResults'][PACKAGE_NAME] = {fromCache: false};
      if (fetched) {
        processPackageData(fetched);
        fetched = null;
      } else {
        fetchedCallback = processPackageData;
      }

    }
    if (Module['calledRun']) {
      runWithFS(Module);
    } else {
      (Module['preRun'] ??= []).push(runWithFS); // FS is not initialized yet, wait for it
    }

    }
    loadPackage({"files": [{"filename": "/pc-bios/QEMU,cgthree.bin", "start": 0, "end": 850}, {"filename": "/pc-bios/QEMU,tcx.bin", "start": 850, "end": 2252}, {"filename": "/pc-bios/README", "start": 2252, "end": 6300}, {"filename": "/pc-bios/bamboo.dtb", "start": 6300, "end": 9511}, {"filename": "/pc-bios/bamboo.dts", "start": 9511, "end": 14150}, {"filename": "/pc-bios/bios-256k.bin", "start": 14150, "end": 276294}, {"filename": "/pc-bios/bios-microvm.bin", "start": 276294, "end": 407366}, {"filename": "/pc-bios/bios.bin", "start": 407366, "end": 538438}, {"filename": "/pc-bios/canyonlands.dtb", "start": 538438, "end": 548217}, {"filename": "/pc-bios/canyonlands.dts", "start": 548217, "end": 563983}, {"filename": "/pc-bios/descriptors/50-edk2-i386-secure.json", "start": 563983, "end": 564687}, {"filename": "/pc-bios/descriptors/50-edk2-x86_64-secure.json", "start": 564687, "end": 565416}, {"filename": "/pc-bios/descriptors/60-edk2-aarch64.json", "start": 565416, "end": 566026}, {"filename": "/pc-bios/descriptors/60-edk2-arm.json", "start": 566026, "end": 566624}, {"filename": "/pc-bios/descriptors/60-edk2-i386.json", "start": 566624, "end": 567279}, {"filename": "/pc-bios/descriptors/60-edk2-x86_64.json", "start": 567279, "end": 567959}, {"filename": "/pc-bios/descriptors/meson.build", "start": 567959, "end": 568462}, {"filename": "/pc-bios/edk2-aarch64-code.fd.bz2", "start": 568462, "end": 2142023}, {"filename": "/pc-bios/edk2-arm-code.fd.bz2", "start": 2142023, "end": 3702989}, {"filename": "/pc-bios/edk2-arm-vars.fd.bz2", "start": 3702989, "end": 3703252}, {"filename": "/pc-bios/edk2-i386-code.fd.bz2", "start": 3703252, "end": 5473662}, {"filename": "/pc-bios/edk2-i386-secure-code.fd.bz2", "start": 5473662, "end": 7595480}, {"filename": "/pc-bios/edk2-i386-vars.fd.bz2", "start": 7595480, "end": 7595670}, {"filename": "/pc-bios/edk2-licenses.txt", "start": 7595670, "end": 7638573}, {"filename": "/pc-bios/edk2-riscv-code.fd.bz2", "start": 7638573, "end": 8815975}, {"filename": "/pc-bios/edk2-riscv-vars.fd.bz2", "start": 8815975, "end": 8816206}, {"filename": "/pc-bios/edk2-x86_64-code.fd.bz2", "start": 8816206, "end": 10704127}, {"filename": "/pc-bios/edk2-x86_64-microvm.fd.bz2", "start": 10704127, "end": 12486756}, {"filename": "/pc-bios/edk2-x86_64-secure-code.fd.bz2", "start": 12486756, "end": 14687457}, {"filename": "/pc-bios/efi-e1000.rom", "start": 14687457, "end": 14846689}, {"filename": "/pc-bios/efi-e1000e.rom", "start": 14846689, "end": 15005921}, {"filename": "/pc-bios/efi-eepro100.rom", "start": 15005921, "end": 15165153}, {"filename": "/pc-bios/efi-ne2k_pci.rom", "start": 15165153, "end": 15322849}, {"filename": "/pc-bios/efi-pcnet.rom", "start": 15322849, "end": 15480545}, {"filename": "/pc-bios/efi-rtl8139.rom", "start": 15480545, "end": 15641313}, {"filename": "/pc-bios/efi-virtio.rom", "start": 15641313, "end": 15802081}, {"filename": "/pc-bios/efi-vmxnet3.rom", "start": 15802081, "end": 15958753}, {"filename": "/pc-bios/hppa-firmware.img", "start": 15958753, "end": 16640141}, {"filename": "/pc-bios/keymaps/ar", "start": 16640141, "end": 16668746}, {"filename": "/pc-bios/keymaps/bepo", "start": 16668746, "end": 16696555}, {"filename": "/pc-bios/keymaps/cz", "start": 16696555, "end": 16725764}, {"filename": "/pc-bios/keymaps/da", "start": 16725764, "end": 16754994}, {"filename": "/pc-bios/keymaps/de", "start": 16754994, "end": 16784177}, {"filename": "/pc-bios/keymaps/de-ch", "start": 16784177, "end": 16813391}, {"filename": "/pc-bios/keymaps/en-gb", "start": 16813391, "end": 16842610}, {"filename": "/pc-bios/keymaps/en-us", "start": 16842610, "end": 16869696}, {"filename": "/pc-bios/keymaps/es", "start": 16869696, "end": 16898899}, {"filename": "/pc-bios/keymaps/et", "start": 16898899, "end": 16926190}, {"filename": "/pc-bios/keymaps/fi", "start": 16926190, "end": 16954794}, {"filename": "/pc-bios/keymaps/fo", "start": 16954794, "end": 16984011}, {"filename": "/pc-bios/keymaps/fr", "start": 16984011, "end": 17013215}, {"filename": "/pc-bios/keymaps/fr-be", "start": 17013215, "end": 17042426}, {"filename": "/pc-bios/keymaps/fr-ca", "start": 17042426, "end": 17069990}, {"filename": "/pc-bios/keymaps/fr-ch", "start": 17069990, "end": 17099205}, {"filename": "/pc-bios/keymaps/hr", "start": 17099205, "end": 17128460}, {"filename": "/pc-bios/keymaps/hu", "start": 17128460, "end": 17157667}, {"filename": "/pc-bios/keymaps/is", "start": 17157667, "end": 17186921}, {"filename": "/pc-bios/keymaps/it", "start": 17186921, "end": 17216233}, {"filename": "/pc-bios/keymaps/ja", "start": 17216233, "end": 17243396}, {"filename": "/pc-bios/keymaps/lt", "start": 17243396, "end": 17272562}, {"filename": "/pc-bios/keymaps/lv", "start": 17272562, "end": 17301180}, {"filename": "/pc-bios/keymaps/meson.build", "start": 17301180, "end": 17302623}, {"filename": "/pc-bios/keymaps/mk", "start": 17302623, "end": 17330308}, {"filename": "/pc-bios/keymaps/nl", "start": 17330308, "end": 17359576}, {"filename": "/pc-bios/keymaps/no", "start": 17359576, "end": 17389139}, {"filename": "/pc-bios/keymaps/pl", "start": 17389139, "end": 17418466}, {"filename": "/pc-bios/keymaps/pt", "start": 17418466, "end": 17447661}, {"filename": "/pc-bios/keymaps/pt-br", "start": 17447661, "end": 17476836}, {"filename": "/pc-bios/keymaps/ru", "start": 17476836, "end": 17504540}, {"filename": "/pc-bios/keymaps/sl", "start": 17504540, "end": 17509172}, {"filename": "/pc-bios/keymaps/sv", "start": 17509172, "end": 17512518}, {"filename": "/pc-bios/keymaps/th", "start": 17512518, "end": 17540347}, {"filename": "/pc-bios/keymaps/tr", "start": 17540347, "end": 17569489}, {"filename": "/pc-bios/kvmvapic.bin", "start": 17569489, "end": 17578705}, {"filename": "/pc-bios/linuxboot.bin", "start": 17578705, "end": 17579729}, {"filename": "/pc-bios/linuxboot_dma.bin", "start": 17579729, "end": 17581265}, {"filename": "/pc-bios/meson.build", "start": 17581265, "end": 17583730}, {"filename": "/pc-bios/multiboot.bin", "start": 17583730, "end": 17584754}, {"filename": "/pc-bios/multiboot_dma.bin", "start": 17584754, "end": 17585778}, {"filename": "/pc-bios/npcm7xx_bootrom.bin", "start": 17585778, "end": 17586546}, {"filename": "/pc-bios/openbios-ppc", "start": 17586546, "end": 18263742}, {"filename": "/pc-bios/openbios-sparc32", "start": 18263742, "end": 18645822}, {"filename": "/pc-bios/openbios-sparc64", "start": 18645822, "end": 20239230}, {"filename": "/pc-bios/opensbi-riscv32-generic-fw_dynamic.bin", "start": 20239230, "end": 20374606}, {"filename": "/pc-bios/opensbi-riscv64-generic-fw_dynamic.bin", "start": 20374606, "end": 20512974}, {"filename": "/pc-bios/optionrom/Makefile", "start": 20512974, "end": 20515052}, {"filename": "/pc-bios/optionrom/flat.lds", "start": 20515052, "end": 20515122}, {"filename": "/pc-bios/optionrom/kvmvapic.S", "start": 20515122, "end": 20520355}, {"filename": "/pc-bios/optionrom/linuxboot.S", "start": 20520355, "end": 20524878}, {"filename": "/pc-bios/optionrom/linuxboot_dma.c", "start": 20524878, "end": 20531049}, {"filename": "/pc-bios/optionrom/multiboot.S", "start": 20531049, "end": 20536219}, {"filename": "/pc-bios/optionrom/multiboot_dma.S", "start": 20536219, "end": 20536267}, {"filename": "/pc-bios/optionrom/optionrom.h", "start": 20536267, "end": 20544887}, {"filename": "/pc-bios/optionrom/optrom.h", "start": 20544887, "end": 20547489}, {"filename": "/pc-bios/optionrom/optrom_fw_cfg.h", "start": 20547489, "end": 20550111}, {"filename": "/pc-bios/optionrom/pvh.S", "start": 20550111, "end": 20554437}, {"filename": "/pc-bios/optionrom/pvh_main.c", "start": 20554437, "end": 20558974}, {"filename": "/pc-bios/palcode-clipper", "start": 20558974, "end": 20712702}, {"filename": "/pc-bios/petalogix-ml605.dtb", "start": 20712702, "end": 20722584}, {"filename": "/pc-bios/petalogix-ml605.dts", "start": 20722584, "end": 20732886}, {"filename": "/pc-bios/petalogix-s3adsp1800.dtb", "start": 20732886, "end": 20741047}, {"filename": "/pc-bios/petalogix-s3adsp1800.dts", "start": 20741047, "end": 20749123}, {"filename": "/pc-bios/pvh.bin", "start": 20749123, "end": 20750659}, {"filename": "/pc-bios/pxe-e1000.rom", "start": 20750659, "end": 20817731}, {"filename": "/pc-bios/pxe-eepro100.rom", "start": 20817731, "end": 20879171}, {"filename": "/pc-bios/pxe-ne2k_pci.rom", "start": 20879171, "end": 20940611}, {"filename": "/pc-bios/pxe-pcnet.rom", "start": 20940611, "end": 21002051}, {"filename": "/pc-bios/pxe-rtl8139.rom", "start": 21002051, "end": 21063491}, {"filename": "/pc-bios/pxe-virtio.rom", "start": 21063491, "end": 21123907}, {"filename": "/pc-bios/qboot.rom", "start": 21123907, "end": 21189443}, {"filename": "/pc-bios/qemu-nsis.bmp", "start": 21189443, "end": 21343985}, {"filename": "/pc-bios/qemu-nsis.ico", "start": 21343985, "end": 21348831}, {"filename": "/pc-bios/qemu.rsrc", "start": 21348831, "end": 21483453}, {"filename": "/pc-bios/qemu_logo.svg", "start": 21483453, "end": 21515900}, {"filename": "/pc-bios/qemu_vga.ndrv", "start": 21515900, "end": 21534652}, {"filename": "/pc-bios/s390-ccw.img", "start": 21534652, "end": 21577260}, {"filename": "/pc-bios/s390-ccw/Makefile", "start": 21577260, "end": 21579989}, {"filename": "/pc-bios/s390-ccw/bootmap.c", "start": 21579989, "end": 21608969}, {"filename": "/pc-bios/s390-ccw/bootmap.h", "start": 21608969, "end": 21623992}, {"filename": "/pc-bios/s390-ccw/bswap.h", "start": 21623992, "end": 21624942}, {"filename": "/pc-bios/s390-ccw/cio.c", "start": 21624942, "end": 21637675}, {"filename": "/pc-bios/s390-ccw/cio.h", "start": 21637675, "end": 21651494}, {"filename": "/pc-bios/s390-ccw/dasd-ipl.c", "start": 21651494, "end": 21658004}, {"filename": "/pc-bios/s390-ccw/dasd-ipl.h", "start": 21658004, "end": 21658416}, {"filename": "/pc-bios/s390-ccw/helper.h", "start": 21658416, "end": 21659473}, {"filename": "/pc-bios/s390-ccw/iplb.h", "start": 21659473, "end": 21662474}, {"filename": "/pc-bios/s390-ccw/jump2ipl.c", "start": 21662474, "end": 21665318}, {"filename": "/pc-bios/s390-ccw/libc.c", "start": 21665318, "end": 21667511}, {"filename": "/pc-bios/s390-ccw/libc.h", "start": 21667511, "end": 21669276}, {"filename": "/pc-bios/s390-ccw/main.c", "start": 21669276, "end": 21677245}, {"filename": "/pc-bios/s390-ccw/menu.c", "start": 21677245, "end": 21683330}, {"filename": "/pc-bios/s390-ccw/netboot.mak", "start": 21683330, "end": 21685559}, {"filename": "/pc-bios/s390-ccw/netmain.c", "start": 21685559, "end": 21700159}, {"filename": "/pc-bios/s390-ccw/s390-arch.h", "start": 21700159, "end": 21704720}, {"filename": "/pc-bios/s390-ccw/s390-ccw.h", "start": 21704720, "end": 21708896}, {"filename": "/pc-bios/s390-ccw/s390-time.h", "start": 21708896, "end": 21709256}, {"filename": "/pc-bios/s390-ccw/sclp.c", "start": 21709256, "end": 21713006}, {"filename": "/pc-bios/s390-ccw/sclp.h", "start": 21713006, "end": 21716229}, {"filename": "/pc-bios/s390-ccw/scsi.h", "start": 21716229, "end": 21723539}, {"filename": "/pc-bios/s390-ccw/start.S", "start": 21723539, "end": 21726640}, {"filename": "/pc-bios/s390-ccw/virtio-blkdev.c", "start": 21726640, "end": 21732773}, {"filename": "/pc-bios/s390-ccw/virtio-net.c", "start": 21732773, "end": 21736449}, {"filename": "/pc-bios/s390-ccw/virtio-scsi.c", "start": 21736449, "end": 21750751}, {"filename": "/pc-bios/s390-ccw/virtio-scsi.h", "start": 21750751, "end": 21752835}, {"filename": "/pc-bios/s390-ccw/virtio.c", "start": 21752835, "end": 21762043}, {"filename": "/pc-bios/s390-ccw/virtio.h", "start": 21762043, "end": 21770028}, {"filename": "/pc-bios/s390-netboot.img", "start": 21770028, "end": 21837260}, {"filename": "/pc-bios/skiboot.lid", "start": 21837260, "end": 24364500}, {"filename": "/pc-bios/slof.bin", "start": 24364500, "end": 25359500}, {"filename": "/pc-bios/u-boot-sam460-20100605.bin", "start": 25359500, "end": 25883788}, {"filename": "/pc-bios/u-boot.e500", "start": 25883788, "end": 26305508}, {"filename": "/pc-bios/vgabios-ati.bin", "start": 26305508, "end": 26344932}, {"filename": "/pc-bios/vgabios-bochs-display.bin", "start": 26344932, "end": 26373604}, {"filename": "/pc-bios/vgabios-cirrus.bin", "start": 26373604, "end": 26412516}, {"filename": "/pc-bios/vgabios-qxl.bin", "start": 26412516, "end": 26451940}, {"filename": "/pc-bios/vgabios-ramfb.bin", "start": 26451940, "end": 26480612}, {"filename": "/pc-bios/vgabios-stdvga.bin", "start": 26480612, "end": 26520036}, {"filename": "/pc-bios/vgabios-virtio.bin", "start": 26520036, "end": 26559460}, {"filename": "/pc-bios/vgabios-vmware.bin", "start": 26559460, "end": 26598884}, {"filename": "/pc-bios/vgabios.bin", "start": 26598884, "end": 26637796}, {"filename": "/pc-bios/vof-nvram.bin", "start": 26637796, "end": 26654180}, {"filename": "/pc-bios/vof.bin", "start": 26654180, "end": 26657636}, {"filename": "/pc-bios/vof/Makefile", "start": 26657636, "end": 26658436}, {"filename": "/pc-bios/vof/bootmem.c", "start": 26658436, "end": 26658747}, {"filename": "/pc-bios/vof/ci.c", "start": 26658747, "end": 26660629}, {"filename": "/pc-bios/vof/entry.S", "start": 26660629, "end": 26661586}, {"filename": "/pc-bios/vof/libc.c", "start": 26661586, "end": 26662584}, {"filename": "/pc-bios/vof/main.c", "start": 26662584, "end": 26663182}, {"filename": "/pc-bios/vof/vof.h", "start": 26663182, "end": 26664393}, {"filename": "/pc-bios/vof/vof.lds", "start": 26664393, "end": 26665012}], "remote_package_size": 26665012});

  })();

