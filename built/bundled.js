import { openpty } from "xterm-pty";
import * as xterm from "@xterm/xterm";
async function WorkerWrapper() {
  let t = new xterm.Terminal();
  let { master, slave } = openpty();
  t.loadAddon(master);
  t.open(document.querySelector("#term"));
  let ov = await fetch("/OVMF.fd");
  let ab = await ov.arrayBuffer();
  Module.preRun.push(() => {
    Module.FS.writeFile("/bios", new Uint8Array(ab));
  });
  let args = ["--run-steps", "100", "-L", "/pc-bios/", "-nic", "none", "-display", "wasm", "-vga", "std", "-monitor", "stdio", "-m", "1G", "-accel", "tcg,tb-size=500", "-bios", "/bios"];
  Module.arguments = args;
  Module.pty = slave;
  Module["mainScriptUrlOrBlob"] = "/qemu-system-x86_64.js";
  let script = await import(location.origin + "/qemu-system-x86_64.js");
  await script.default(Module);
  var oldPoll = Module["TTY"].stream_ops.poll;
  var pty = Module["pty"];
  Module["TTY"].stream_ops.poll = function(stream, timeout) {
    if (!pty.readable) {
      return (pty.readable ? 1 : 0) | (pty.writable ? 4 : 0);
    }
    return oldPoll.call(stream, timeout);
  };
}
onload = WorkerWrapper;
