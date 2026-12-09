const express = require('express');
const http = require('http');
const path = require('path');
const { Server } = require('socket.io');
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');

const app = express();
const server = http.createServer(app);
const io = new Server(server, { cors: { origin: '*' } });

const PORT = process.env.PORT || 3000;
const SERIAL_PORT_PATH = process.env.SERIAL_PORT || 'COM3';
const BAUD_RATE = 9600;

app.use(express.json());
app.use(express.static(path.join(__dirname, '../dashboard/public')));

function initSerial() {
  try {
    const port = new SerialPort({
      path: SERIAL_PORT_PATH,
      baudRate: BAUD_RATE,
      autoOpen: false
    });
    const parser = port.pipe(new ReadlineParser({ delimiter: '\r\n' }));

    port.open((err) => {
      if (err) {
        console.warn(
          `[Gateway] Serial port ${SERIAL_PORT_PATH} unavailable. ` +
          'The dashboard can still run with the simulator.'
        );
        return;
      }
      console.log(`[Gateway] Connected to Inkanini RS485 hardware on ${SERIAL_PORT_PATH}`);
    });

    port.on('error', (err) => {
      console.warn(`[Gateway] Serial error: ${err.message}`);
    });

    parser.on('data', (line) => {
      try {
        const packet = JSON.parse(line.trim());
        io.emit('firewall_packet', {
          ...packet,
          timestamp: packet.timestamp || new Date().toISOString()
        });
      } catch {
        io.emit('uart_log', line.trim());
      }
    });
  } catch (err) {
    console.warn(`[Gateway] Running in standalone dashboard mode: ${err.message}`);
  }
}

app.post('/api/inject', (req, res) => {
  if (!req.body || typeof req.body !== 'object') {
    return res.status(400).json({ ok: false, error: 'JSON packet required' });
  }

  const packet = {
    ...req.body,
    timestamp: req.body.timestamp || new Date().toISOString()
  };
  io.emit('firewall_packet', packet);
  return res.json({ ok: true, packet });
});

io.on('connection', (socket) => {
  socket.emit('gateway_status', {
    serialPort: SERIAL_PORT_PATH,
    baudRate: BAUD_RATE,
    connected: false
  });
});

initSerial();

server.listen(PORT, () => {
  console.log(`[Inkanini SOC] Dashboard and gateway live at http://localhost:${PORT}`);
});
