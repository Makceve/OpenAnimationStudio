const t=require('node:test'),a=require('node:assert/strict'),fs=require('node:fs'),crypto=require('node:crypto');
require('./vendor/dist/char.js');
const skin=require('./vendor/skins/mannequin.js'),{compile}=require('./bridge'),s=fs.readFileSync(__dirname+'/demo.char','utf8');
function mk(x=s){return compile(x,{style:{},innerHTML:''},{mannequin:skin});}
function hash(s){return crypto.createHash('sha256').update(s).digest('hex')}
t('actual runtime compiles and draws timed frames',()=>{const m=mk();a.equal(m.duration,6);a.match(m.seek(0),/^<svg/);a.notEqual(hash(m.seek(0)),hash(m.seek(2)));a.notEqual(hash(m.seek(3)),hash(m.seek(5)));m.destroy();});
t('reordered seek deterministic',()=>{const m=mk(),h=hash(m.seek(2.3));m.seek(0);m.seek(5.9);a.equal(hash(m.seek(2.3)),h);m.destroy();});
t('unknown action rejected upstream',()=>{a.throws(()=>mk(s.replace('wave()','nonesuch()')),/no action/);});
t('off-stage move rejected upstream',()=>{a.throws(()=>mk(s.replace('to=520','to=9999')),/off the stage/);});
t('invalid times and duration rejected',()=>{const m=mk();a.throws(()=>m.seek(-1));a.throws(()=>m.seek(NaN));a.throws(()=>m.seek(7));a.throws(()=>mk(s.replace('6s','301s')),/Duration/);});
t('markup refused',()=>a.throws(()=>mk(s+'<script>'),/Markup/));
