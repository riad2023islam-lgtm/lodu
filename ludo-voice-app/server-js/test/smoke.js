process.env.PORT = '3999';
const assert = require('assert');
const { io: connect } = require('socket.io-client');
const { io } = require('../src/server');

const a = connect('http://localhost:3999');
const b = connect('http://localhost:3999');
const next = (s, pred) => new Promise((res) => s.on('state', function f(m) {
  if (pred(m)) { s.off('state', f); res(m); }
}));

(async () => {
  const room = await new Promise((r) => a.emit('create', r));
  const joined = await new Promise((r) => b.emit('join', room.code, r));
  assert.strictEqual(joined.seat, 2);
  const started = next(a, (m) => m.game);
  a.emit('start');
  await started;
  const rolled = next(b, (m) => m.rolled);
  a.emit('roll');
  assert((await rolled).rolled >= 1);
  console.log('Server test passed');
  a.close(); b.close(); io.close(); process.exit(0);
})();
setTimeout(() => process.exit(1), 5000);
