import { SerialPort } from "serialport";

// 8 byte, tiap byte = 8 bit (nilai 0x00 - 0xFF)
// const data = Buffer.from([0x02, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08]);

const data = Buffer.from([0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00]);

const sleep = (ms) => new Promise((resolve) => setTimeout(resolve, ms));

const port = new SerialPort({
    path: '/dev/ttyUSB0', // CONFIGURE
    baudRate: 115200, // CONFIGURE
    dataBits: 8,
    stopBits: 1,
    parity: "none",
    autoOpen: false,
});

function openPort () {
    return new Promise((resolve, reject) => {
        port.open((error) => (error ? reject(error) : resolve()));
    });
}
function writePort (buffer) {
    return new Promise((resolve, reject) => {
        port.write(buffer, (error) => (error ? reject(error) : resolve()));
    });
}
function drainPort () {
    return new Promise((resolve, reject) => {
        port.drain((error) => (error ? reject(error) : resolve()));
    });
}

async function main () {
    try {
        // await openPort();
        console.log(`Port ${port.path} terbuka (${port.baudRate} baud)`);
        await writePort(data);
        await drainPort();
        console.log(`Terkirim ${data.length} byte:`, data.toString("hex"));
        // port.close();
        // console.log("Port Ditutup");
    } catch (error) {
        console.log(`Gagal: ${error.message}`);
        process.exit(1);
    }
}

// Tampilkan balasan dari ESP32 (kalau ada)
port.on("data", async (chunk) => {
    console.log("Diterima dari ESP32 (hex):", chunk.toString("hex"));
    await main()
});

port.on("error", (error) => {
    console.log(`Serial error: ${error.message}`);
});

await openPort();
await main();

// try {
//     await openPort();
//     console.log(`Port ${port.path} terbuka (${port.baudRate} baud)`);

//     // ESP32 biasanya reset saat port dibuka (DTR/RTS), tunggu sampai booting selesai
//     // await sleep(2000);

//     await writePort(data);
//     await drainPort(); // pastikan semua byte benar-benar keluar
//     console.log(`Terkirim ${data.length} byte:`, data.toString("hex"));

//     // Beri waktu untuk membaca balasan, lalu tutup
//     await sleep(1000);
//     port.close();
// } catch (error) {
//     console.log(`Gagal: ${error.message}`);
//     process.exit(1);
// }