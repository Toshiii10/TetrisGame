(() => {
  'use strict';
  const {Tetris,SHAPES}=window.TetrisRules;
  const $=id=>document.getElementById(id);
  const game=new Tetris();
  const canvas=$('board'), ctx=canvas.getContext('2d'), size=36;
  const colors={I:'#66d9e8',J:'#7d9bff',L:'#ffae73',O:'#ebd575',S:'#b4e783',T:'#ba94ed',Z:'#ee8399'};
  let state='ready', best=0, sound=false, audioContext;
  let last=0, gravity=0, grounded=0, lockResets=0, elapsed=0, toastTimer;
  const keys=new Map();
  try { best=Number(localStorage.getItem('after-hours-tetris-best'))||0; } catch {}
  function tone(freq=300,duration=.06,type='sine') {
    if(!sound) return;
    try {
      audioContext ||= new (window.AudioContext||window.webkitAudioContext)();
      audioContext.resume();
      const oscillator=audioContext.createOscillator(), gain=audioContext.createGain();
      oscillator.type=type; oscillator.frequency.setValueAtTime(freq,audioContext.currentTime);
      gain.gain.setValueAtTime(.055,audioContext.currentTime);
      gain.gain.exponentialRampToValueAtTime(.001,audioContext.currentTime+duration);
      oscillator.connect(gain); gain.connect(audioContext.destination);
      oscillator.start(); oscillator.stop(audioContext.currentTime+duration);
    } catch {}
  }
  function block(context,x,y,color,unit,ghost=false) {
    const px=x*unit,py=y*unit;
    if(ghost) {
      context.strokeStyle=color+'77'; context.lineWidth=1.4;
      context.strokeRect(px+3,py+3,unit-6,unit-6);
      context.fillStyle=color+'0c'; context.fillRect(px+3,py+3,unit-6,unit-6); return;
    }
    context.fillStyle=color; context.fillRect(px+1.5,py+1.5,unit-3,unit-3);
    context.fillStyle='#ffffff35'; context.fillRect(px+3,py+3,unit-6,2);
    context.fillStyle='#00000015'; context.fillRect(px+3,py+unit-5,unit-6,2);
  }
  function drawPiece(piece,y,ghost=false) {
    piece.matrix.forEach((row,dy)=>row.forEach((cell,dx)=>{
      if(cell && y+dy>=0) block(ctx,piece.x+dx,y+dy,colors[piece.type],size,ghost);
    }));
  }
  function preview(id,types) {
    const c=$(id), context=c.getContext('2d');
    context.clearRect(0,0,c.width,c.height);
    types.forEach((type,index)=>{
      if(!type) return;
      const matrix=SHAPES[type], cells=[];
      matrix.forEach((row,y)=>row.forEach((cell,x)=>{if(cell) cells.push([x,y]);}));
      const minX=Math.min(...cells.map(c=>c[0])), maxX=Math.max(...cells.map(c=>c[0]));
      const minY=Math.min(...cells.map(c=>c[1])), maxY=Math.max(...cells.map(c=>c[1]));
      const unit=23, slot=c.height/types.length;
      context.save(); context.translate((c.width-(maxX-minX+1)*unit)/2, index*slot+(slot-(maxY-minY+1)*unit)/2);
      cells.forEach(([x,y])=>block(context,x-minX,y-minY,colors[type],unit)); context.restore();
    });
  }
  function draw() {
    ctx.fillStyle='#111117'; ctx.fillRect(0,0,360,720);
    ctx.strokeStyle='#ffffff06'; ctx.lineWidth=1;
    for(let x=0;x<=10;x++){ctx.beginPath();ctx.moveTo(x*size,0);ctx.lineTo(x*size,720);ctx.stroke();}
    for(let y=0;y<=20;y++){ctx.beginPath();ctx.moveTo(0,y*size);ctx.lineTo(360,y*size);ctx.stroke();}
    game.board.forEach((row,y)=>row.forEach((type,x)=>{if(type) block(ctx,x,y,colors[type],size);}));
    if(state==='playing' || state==='paused') {drawPiece(game.piece,game.ghostY(),true);drawPiece(game.piece,game.piece.y);}
  }
  function sync() {
    if(game.score>best) {
      best=game.score;
      try {localStorage.setItem('after-hours-tetris-best',String(best));} catch {}
    }
    $('score').textContent=String(game.score).padStart(6,'0');
    $('best').textContent=String(best).padStart(6,'0');
    $('level').textContent=String(game.level).padStart(2,'0');
    $('lines').textContent=String(game.lines).padStart(2,'0');
    $('progress').style.width=(game.lines%10)*10+'%';
    $('level-hint').textContent=`${10-game.lines%10} lines to the next level`;
    preview('hold',[game.held]); preview('next',game.queue.slice(0,5));
    $('hold').style.opacity=game.holdUsed ? '.4' : '1';
  }
  function overlay(title,copy,button,hint) {
    $('overlay-title').innerHTML=title; $('overlay-copy').innerHTML=copy;
    $('start').innerHTML=button+' <span>↵</span>'; $('overlay-hint').textContent=hint;
    $('overlay').classList.remove('hidden');
  }
  function updateStatus() {
    $('status').textContent=({ready:'READY WHEN YOU ARE',playing:'IN THE FLOW',paused:'TAKE YOUR TIME',over:'A GOOD RUN'})[state];
    $('pause').textContent=state==='paused'?'▷':'Ⅱ';
    $('pause').setAttribute('aria-label',state==='paused'?'Resume game':'Pause game');
    $('status-light').style.background=state==='playing'?'#d2ff80':'#93919f';
  }
  function start() {
    restartPending=false;$('restart').innerHTML='Restart run <span>↻</span>';$('time').textContent='00:00';
    game.reset(); state='playing'; gravity=0;grounded=0;lockResets=0;elapsed=0;keys.clear();
    clearTimeout(toastTimer);$('toast').classList.remove('show');
    $('overlay').classList.add('hidden'); updateStatus(); sync(); draw();tone(520,.1);
  }
  function pause() {
    if(state==='playing') {state='paused';keys.clear();overlay('Catch your breath.','Your blocks will be right here.','Keep playing','or press P to resume');}
    else if(state==='paused') {state='playing';$('overlay').classList.add('hidden');}
    updateStatus();
  }
  function finishLock(cleared) {
    gravity=0;grounded=0;lockResets=0;
    if(cleared) {
      $('toast').textContent=['','SINGLE +','DOUBLE +','TRIPLE +','TETRIS!'][cleared];
      $('toast').classList.add('show'); clearTimeout(toastTimer);
      toastTimer=setTimeout(()=>$('toast').classList.remove('show'),950);
      tone(330+cleared*140,.22,'triangle');
    } else tone(150,.07,'triangle');
    if(game.over) {
      state='over';keys.clear();updateStatus();
      overlay('Another round?','You scored '+game.score.toLocaleString()+' points.<br>Every stack is a fresh start.','Play again','or press Enter to play again');
    }
    sync();
  }
  function action(name) {
    if(state!=='playing') return;
    let moved=false;
    if(name==='left') moved=game.move(-1);
    if(name==='right') moved=game.move(1);
    if(name==='rotate' || name==='counter') {moved=game.rotate(name==='counter'?-1:1);if(moved) tone(420);}
    if(name==='down') {if(game.move(0,1)){game.score++;gravity=0;sync();}}
    if(name==='drop') {finishLock(game.hardDrop());}
    if(name==='hold' && game.hold()) {gravity=0;grounded=0;lockResets=0;sync();tone(250);if(game.over) finishLock(0);}
    if(moved && grounded>0 && lockResets<15) {grounded=0;lockResets++;}
    draw();
  }
  const bindings={ArrowLeft:'left',ArrowRight:'right',ArrowDown:'down',ArrowUp:'rotate',KeyX:'rotate',KeyZ:'counter',Space:'drop',KeyC:'hold',ShiftLeft:'hold',ShiftRight:'hold'};
  window.addEventListener('keydown',event=>{
    if(event.target instanceof HTMLElement && /INPUT|TEXTAREA|SELECT/.test(event.target.tagName)) return;
    if(bindings[event.code] || ['Enter','KeyP','Escape'].includes(event.code)) event.preventDefault();
    if(event.repeat) return;
    if(event.code==='Enter') {if(state==='ready'||state==='over') start();else if(state==='paused') pause();return;}
    if(event.code==='KeyP'||event.code==='Escape'){pause();return;}
    if(state!=='playing') return;
    const name=bindings[event.code];
    if(name){action(name);if(['left','right','down'].includes(name)) keys.set(event.code,{name,wait:name==='down'?35:160});}
  });
  window.addEventListener('keyup',event=>keys.delete(event.code));
  window.addEventListener('blur',()=>{keys.clear();if(state==='playing')pause();});
  document.addEventListener('visibilitychange',()=>{if(document.hidden && state==='playing')pause();});
  $('start').addEventListener('click',()=>state==='paused'?pause():start());
  $('pause').addEventListener('click',pause);
  let restartPending=false;
  $('restart').addEventListener('click',()=>{
    if(state==='playing'||state==='paused') {
      if(!restartPending){restartPending=true;if(state==='playing')pause();$('restart').firstChild.textContent='Confirm restart ';return;}
    }
    restartPending=false;$('restart').innerHTML='Restart run <span>↻</span>';start();
  });
  $('sound').addEventListener('click',()=>{
    sound=!sound;$('sound').textContent=sound?'Sound on':'Sound off';$('sound').setAttribute('aria-pressed',String(sound));tone(600,.1);
  });
  document.querySelectorAll('[data-action]').forEach(button=>{
    button.addEventListener('pointerdown',event=>{
      event.preventDefault();button.setPointerCapture(event.pointerId);
      const name=button.dataset.action;action(name);
      if(state==='playing' && ['left','right','down'].includes(name))keys.set('touch'+event.pointerId,{name,wait:name==='down'?35:160});
    });
    const release=event=>keys.delete('touch'+event.pointerId);
    button.addEventListener('pointerup',release);button.addEventListener('pointercancel',release);button.addEventListener('lostpointercapture',release);
  });
  function frame(now) {
    const delta=Math.min(now-last,50);last=now;
    if(state==='playing') {
      elapsed+=delta;gravity+=delta;
      for(const entry of keys.values()) {entry.wait-=delta;if(entry.wait<=0){action(entry.name);entry.wait+=entry.name==='down'?35:50;}}
      if(gravity>=game.interval){gravity=0;game.move(0,1);}
      if(!game.valid(game.piece.matrix,game.piece.x,game.piece.y+1)) {
        grounded+=delta;if(grounded>=450)finishLock(game.lock());
      } else grounded=0;
      $('time').textContent=String(Math.floor(elapsed/60000)).padStart(2,'0')+':'+String(Math.floor(elapsed/1000)%60).padStart(2,'0');
      draw();
    }
    requestAnimationFrame(frame);
  }
  sync();draw();requestAnimationFrame(frame);
})();
