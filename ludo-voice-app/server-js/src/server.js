const { createServer } = require('http');
const { randomInt } = require('crypto');
const { Server } = require('socket.io');
const ludo = require('../build/Release/ludo.node');

const TURN_MS = 20000;
const SEATS = [0, 2, 1, 3]; // 2 players sit opposite
const rooms = new Map();
const http = createServer();
const io = new Server(http);

const publicState = (r) => ({
  code: r.code,
  players: r.seats.map((id) => Boolean(id)),
  game: r.game ? ludo.state(r.game) : null,
});

function update(r, extra = {}) {
  clearTimeout(r.timer);
  if (r.game && ludo.state(r.game).winner < 0) r.timer = setTimeout(() => autoPlay(r), TURN_MS);
  io.to(r.code).emit('state', { ...publicState(r), ...extra });
}

function roll(r) {
  const dice = randomInt(1, 7);
  if (ludo.roll(r.game, dice) >= 0) update(r, { rolled: dice });
}

function move(r, token) {
  const result = ludo.move(r.game, token);
  if (result > 0) update(r, { result });
}

function autoPlay(r) {
  if (!ludo.state(r.game).dice) return roll(r);
  for (let t = 0; t < 4; t++) if (ludo.move(r.game, t) > 0) return update(r);
}

io.on('connection', (socket) => {
  let room = null;
  let seat = -1;
  const reply = (ack, data) => typeof ack === 'function' && ack(data);
  const myTurn = () => room?.game && ludo.state(room.game).turn === seat;

  function join(r, ack) {
    const free = SEATS.find((s) => !r.seats[s]);
    if (room || !r || r.game || free === undefined) return reply(ack, { error: 'cannot join' });
    room = r;
    seat = free;
    r.seats[seat] = socket.id;
    socket.join(r.code);
    reply(ack, { code: r.code, seat });
    update(r);
  }

  socket.on('create', (ack) => {
    if (room) return reply(ack, { error: 'already in room' });
    let code;
    do code = String(randomInt(100000, 1000000)); while (rooms.has(code));
    const r = { code, seats: [null, null, null, null], host: socket.id, game: null };
    rooms.set(code, r);
    join(r, ack);
  });

  socket.on('join', (code, ack) => {
    const r = rooms.get(String(code));
    if (!r) return reply(ack, { error: 'no such room' });
    join(r, ack);
  });

  socket.on('start', () => {
    if (!room || room.game || room.host !== socket.id) return;
    const mask = room.seats.reduce((m, id, s) => (id ? m | (1 << s) : m), 0);
    if (!(mask & (mask - 1))) return;
    room.game = ludo.create(mask);
    update(room);
  });

  socket.on('roll', () => myTurn() && roll(room));
  socket.on('move', (token) => myTurn() && Number.isInteger(token) && move(room, token));

  // WebRTC offer/answer/ICE relay, only inside the same room
  socket.on('voice', (msg) => {
    if (room && room.seats.includes(msg?.to)) io.to(msg.to).emit('voice', { from: socket.id, data: msg.data });
  });

  socket.on('disconnect', () => {
    if (!room) return;
    room.seats[seat] = null;
    const next = room.seats.find(Boolean);
    if (!next) {
      clearTimeout(room.timer);
      rooms.delete(room.code);
      return;
    }
    if (room.host === socket.id) room.host = next;
    io.to(room.code).emit('state', publicState(room));
  });
});

http.listen(process.env.PORT || 3000, () => console.log('Ludo server on', http.address().port));
module.exports = { http, io };
