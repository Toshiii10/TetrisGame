/* Pure game rules: shared by the browser and the Node test suite. */
(function (root) {
  'use strict';
  const SHAPES = {
    I: [[0,0,0,0],[1,1,1,1],[0,0,0,0],[0,0,0,0]],
    J: [[1,0,0],[1,1,1],[0,0,0]], L: [[0,0,1],[1,1,1],[0,0,0]],
    O: [[1,1],[1,1]], S: [[0,1,1],[1,1,0],[0,0,0]],
    T: [[0,1,0],[1,1,1],[0,0,0]], Z: [[1,1,0],[0,1,1],[0,0,0]]
  };
  class Tetris {
    constructor(random = Math.random) { this.random = random; this.reset(); }
    reset() {
      this.board = Array.from({length:20}, () => Array(10).fill(null));
      this.queue = []; this.bag = []; this.score = 0; this.lines = 0;
      this.held = null; this.holdUsed = false; this.over = false; this.combo = -1;
      this.fillQueue(); this.spawn();
    }
    get level() { return 1 + Math.floor(this.lines / 10); }
    get interval() { return Math.max(65, 850 * Math.pow(.8, this.level - 1)); }
    fillQueue() {
      while (this.queue.length < 6) {
        if (!this.bag.length) {
          this.bag = Object.keys(SHAPES);
          for (let i = this.bag.length - 1; i > 0; i--) {
            const j = Math.floor(this.random() * (i + 1));
            [this.bag[i], this.bag[j]] = [this.bag[j], this.bag[i]];
          }
        }
        this.queue.push(this.bag.pop());
      }
    }
    spawn(type) {
      const kind = type || this.queue.shift(); this.fillQueue();
      const matrix = SHAPES[kind].map(row => [...row]);
      this.piece = {type:kind, matrix, x:Math.floor((10-matrix.length)/2), y:-1};
      if (!this.valid()) this.over = true;
    }
    valid(matrix = this.piece.matrix, x = this.piece.x, y = this.piece.y) {
      return matrix.every((row,dy) => row.every((cell,dx) => !cell ||
        (x+dx >= 0 && x+dx < 10 && y+dy < 20 && (y+dy < 0 || !this.board[y+dy][x+dx]))));
    }
    move(dx, dy = 0) {
      if (this.over || !this.valid(this.piece.matrix,this.piece.x+dx,this.piece.y+dy)) return false;
      this.piece.x += dx; this.piece.y += dy; return true;
    }
    rotate(direction = 1) {
      if (this.over || this.piece.type === 'O') return false;
      const old = this.piece.matrix, n = old.length;
      const rotated = old.map((row,y) => row.map((_,x) => direction === 1 ? old[n-1-x][y] : old[x][n-1-y]));
      for (const [dx,dy] of [[0,0],[-1,0],[1,0],[-2,0],[2,0],[0,-1],[-1,-1],[1,-1],[0,-2]]) {
        if (this.valid(rotated,this.piece.x+dx,this.piece.y+dy)) {
          this.piece.matrix = rotated; this.piece.x += dx; this.piece.y += dy; return true;
        }
      }
      return false;
    }
    ghostY() { let y=this.piece.y; while(this.valid(this.piece.matrix,this.piece.x,y+1)) y++; return y; }
    hold() {
      if (this.over || this.holdUsed) return false;
      const type = this.piece.type, held = this.held;
      this.held = type; this.spawn(held); this.holdUsed = true; return true;
    }
    hardDrop() {
      if (this.over) return 0;
      const y = this.ghostY(); this.score += (y-this.piece.y)*2; this.piece.y = y;
      return this.lock();
    }
    lock() {
      if (this.over) return 0;
      let above = false;
      this.piece.matrix.forEach((row,dy) => row.forEach((cell,dx) => {
        if (!cell) return;
        const y=this.piece.y+dy;
        if(y<0) above=true; else this.board[y][this.piece.x+dx]=this.piece.type;
      }));
      if(above) { this.over=true; return 0; }
      const remaining=this.board.filter(row => row.some(cell => !cell));
      const cleared=20-remaining.length, level=this.level;
      this.combo = cleared ? this.combo+1 : -1;
      this.score += [0,100,300,500,800][cleared]*level + (cleared ? this.combo*50*level : 0);
      this.lines += cleared;
      this.board=[...Array.from({length:cleared},()=>Array(10).fill(null)),...remaining];
      this.holdUsed=false; this.spawn(); return cleared;
    }
  }
  const api={Tetris,SHAPES};
  if(typeof module !== 'undefined' && module.exports) module.exports=api;
  else root.TetrisRules=api;
})(typeof window !== 'undefined' ? window : globalThis);
