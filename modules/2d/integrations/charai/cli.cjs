#!/usr/bin/env node
const fs=require('node:fs'), path=require('node:path'),crypto=require('node:crypto');
require('./vendor/dist/char.js');
const {compile}=require('./bridge.js'), mannequin=require('./vendor/skins/mannequin.js');
const args=process.argv.slice(2);
function open(script){const host={style:{},innerHTML:''};return compile(script,host,{mannequin});}
try{
 const [mode,scene,out,tstr]=args;
 if(!['check','frame','frames'].includes(mode)||!scene) throw Error('Usage: node cli.cjs check scene.char | frame scene.char output.svg seconds | frames scene.char output_directory fps');
 const m=open(fs.readFileSync(scene,'utf8'));
 if(mode==='check') console.log(JSON.stringify({duration:m.duration,diagnostics:m.diagnostics,actors:m.film.actors.map(a=>a.name)},null,2));
 else if(mode==='frame') fs.writeFileSync(out,m.seek(Number(tstr)));
 else{
   const fps=Number(tstr);
   if(!Number.isInteger(fps)||fps<1||fps>60||Math.ceil(m.duration*fps)>1800) throw Error("Use 1–60 fps, maximum 1800 frames per bounded batch");
   // New isolated output directory only; never overwrite a production scene.
   fs.mkdirSync(out);
   const count=Math.ceil(m.duration*fps);
   for(let i=0;i<count;i++) fs.writeFileSync(path.join(out,`frame_${String(i).padStart(5,'0')}.svg`),m.seek(i/fps));
   console.log(JSON.stringify({frames:count,fps,duration:m.duration}));
 }
 m.destroy();
}catch(e){console.error(e.message);process.exitCode=1;}
