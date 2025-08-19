import { openpty } from 'xterm-pty'
import {ws} from 'msw';
import {setupWorker} from 'msw/browser';
import *  as ip from 'tcpip';

import * as xterm from '@xterm/xterm'
// let textArea = document.createElement('textarea');
// document.body.appendChild(textArea);

async function WorkerWrapper() {
    // console.log(Module);
    
    let t = new xterm.Terminal();
    
    let { master, slave } = openpty();

    // t.loadAddon(master);    
    t.loadAddon(master);
    t.open(document.querySelector('#term') as HTMLElement);
    // master.onWrite((arg)=>{
    //     textArea.value+=new TextDecoder().decode(arg[0]);

    //     arg[1]();
    // })

    // master.activate(t);
  
    // slave.read();
    // let cv = document.querySelector('canvas') as any;
    let ov = await fetch('/OVMF.fd')
    let ab = await ov.arrayBuffer();
    Module.preRun.push(() => {
        Module.FS.writeFile('/bios', new Uint8Array(ab));
    })
    // cv.onclick = ()=>cv.requestFullscreen();
    // t.open(document.querySelector('#term'));
    let args = ['--run-steps', '100', '-L', '/pc-bios/', '-nic', 'none', '-display', 'wasm', '-vga', 'std', '-monitor', 'stdio', '-m', '1G', '-accel', 'tcg,tb-size=500', '-bios', '/bios'];
    Module.arguments = args;


    Module.pty = slave;
  

    Module['mainScriptUrlOrBlob'] = "/qemu-system-x86_64.js";
    let script = await import(location.origin + '/qemu-system-x86_64.js');
    await script.default(Module);
    var oldPoll = Module['TTY'].stream_ops.poll;
    var pty = Module['pty'];

    ((Module)['TTY'].stream_ops as any).poll = function (stream: FS.FSStream, timeout: number) {
        if (!pty.readable) {
            return (pty.readable ? 1 : 0) | (pty.writable ? 4 : 0);
        }

        return oldPoll.call(stream, timeout);
    }
}

onload = WorkerWrapper;
