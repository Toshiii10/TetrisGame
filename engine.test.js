const {test}=require('node:test');
const assert=require('node:assert/strict');
const {Tetris,SHAPES}=require('./engine.js');

test('seven-bag randomizer deals each piece once per bag',()=>{
  const g=new Tetris(); const sequence=[g.piece.type];
  for(let i=0;i<13;i++){g.spawn();sequence.push(g.piece.type);}
  assert.equal(new Set(sequence.slice(0,7)).size,7);
  assert.equal(new Set(sequence.slice(7,14)).size,7);
});
test('pieces stop at walls and floor, and hard drop awards distance points',()=>{
  const g=new Tetris();g.spawn('O');
  while(g.move(-1)){} assert.equal(g.piece.x,0);
  assert.equal(g.move(-1),false);
  const distance=g.ghostY()-g.piece.y;
  g.hardDrop();assert.equal(g.score,distance*2);
  assert.equal(g.board[19][0],'O');assert.equal(g.board[18][1],'O');
});
test('hold is allowed once per piece and resets after locking',()=>{
  const g=new Tetris(), initial=g.piece.type;
  assert.equal(g.hold(),true);assert.equal(g.held,initial);
  assert.equal(g.hold(),false);g.hardDrop();
  assert.equal(g.hold(),true);assert.equal(g.piece.type,initial);
  assert.deepEqual(g.piece.matrix,SHAPES[initial]);
});
test('four-line clear scores 800 and leaves an empty board',()=>{
  const g=new Tetris();
  for(let y=16;y<20;y++)g.board[y]=Array.from({length:10},(_,x)=>x===4?null:'J');
  g.spawn('I');assert.equal(g.rotate(),true);
  g.piece.x=2;g.piece.y=16;
  assert.equal(g.valid(),true);assert.equal(g.lock(),4);
  assert.equal(g.lines,4);assert.equal(g.score,800);
  assert.ok(g.board.every(row=>row.every(cell=>cell===null)));
});
test('line clears increase level and speed at ten lines',()=>{
  const g=new Tetris();g.lines=9;const interval=g.interval;
  g.board[19]=Array.from({length:10},(_,x)=>x<2?null:'J');
  g.spawn('O');g.piece.x=0;g.piece.y=18;
  assert.equal(g.lock(),1);assert.equal(g.level,2);assert.equal(g.score,100);assert.ok(g.interval<interval);
});
test('rotations kick away from walls and return after four turns',()=>{
  const g=new Tetris();g.spawn('T');const original=g.piece.matrix.map(row=>[...row]);
  for(let i=0;i<4;i++)assert.equal(g.rotate(),true);
  assert.deepEqual(g.piece.matrix,original);
  g.spawn('I');g.rotate();while(g.move(-1)){}
  assert.equal(g.rotate(),true);assert.ok(g.valid());
});
test('blocked spawn and above-board locking end a game',()=>{
  const g=new Tetris();g.board[0].fill('O');g.spawn('O');assert.equal(g.over,true);
  g.reset();g.spawn('O');g.piece.y=-1;g.lock();assert.equal(g.over,true);
});
test('reset clears an ended game',()=>{
  const g=new Tetris();g.score=999;g.lines=20;g.over=true;g.held='I';g.reset();
  assert.equal(g.score,0);assert.equal(g.lines,0);assert.equal(g.over,false);assert.equal(g.held,null);
  assert.equal(g.queue.length,6);assert.ok(g.valid());
});
