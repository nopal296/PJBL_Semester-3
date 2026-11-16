
// const data = Buffer.from([0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08]);

// console.log(data)

import { SerialPort } from "serialport";


const port = new SerialPort (checkConfiguration ? portConfig : deffaultConfig)

const openPort_promise = new Promise(function(resolve , reject) {
    port.open(function (error) {
        if (error) {
            reject(error)
        } else {
            resolve()
        }
    })
}) 
    
await openPort_promise.then(response => {
    console.log("Port has been open")
    rlInterface.prompt()
}).catch(error => {
    console.log(`Failled to open port ${port.path}`)
    console.log(error.message)
    process.exit()
})

port.write(data, (error) => {
    if (error) return console.log(`Error: ${error.message}`);
    console.log("Terkirim:", Buffer.from(data).toString("hex"));
});

port.write(data , function (error) {
    if (error) return console.log(`Transmit message : ${error}\n`)
    console.log(`Transmit message : ${line}\n`)
    rlInterface.prompt()
})