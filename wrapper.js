function workerInitScript() {
    onmessage = (e)=>{
        let p = e.ports[0];
        if (!p) {
            throw new Error("Invalid start message!");
        }
        
    }
}
