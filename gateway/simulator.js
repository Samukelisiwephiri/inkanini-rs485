const GATEWAY_URL = process.env.GATEWAY_URL || 'http://localhost:3000/api/inject';

const BAKERY_EVENTS = [
  {
    type: 'normal',
    verdict: 'PASSED',
    simpleText: 'Deck Oven #1 temperature and conveyor check (180 C - batch safe)',
    rawHex: '01 03 00 00 00 02 C4 0B',
    reason: 'Safe read request (FC 0x03)'
  },
  {
    type: 'override',
    verdict: 'BLOCKED',
    simpleText: 'Blocked command attempting to overheat the oven to 350 C',
    rawHex: '01 06 00 01 0D AC D8 B4',
    reason: 'Unauthorized write command (FC 0x06)'
  },
  {
    type: 'corrupt',
    verdict: 'BLOCKED',
    simpleText: 'Blocked rogue dough mixer over-speed and communications-loss attack',
    rawHex: '01 10 00 00 00 02 04 FF FF 12 34',
    reason: 'Modbus fuzzing or CRC16 error'
  }
];

async function pushEvent(ev) {
  try {
    const response = await fetch(GATEWAY_URL, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(ev)
    });

    if (!response.ok) {
      throw new Error(`HTTP ${response.status}`);
    }
    console.log(`[BAKERY SIM] ${ev.verdict}: ${ev.simpleText}`);
  } catch (err) {
    console.error('[BAKERY SIM] Start server.js first: http://localhost:3000');
  }
}

console.log('[BAKERY SIM] Streaming simulated bakery traffic...');
setInterval(() => {
  const roll = Math.random();
  const chosen =
    roll < 0.7
      ? BAKERY_EVENTS[0]
      : roll < 0.9
        ? BAKERY_EVENTS[1]
        : BAKERY_EVENTS[2];
  pushEvent(chosen);
}, 1700);
