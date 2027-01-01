/* SquareEyes adapter; pinned CharAI engine, unchanged under vendor/. */
(function(root){
  const MAX_SCRIPT=64000, MAX_DURATION=300;
  function compile(script, host, skins){
    if(typeof script!=="string"||script.length>MAX_SCRIPT) throw Error("Invalid or oversized scene");
    // Local trusted .char authored motion only; no external loading/custom web component attributes.
    if(/[<>\x00]/.test(script)) throw Error("Markup/control bytes are not allowed");
    if(!root.Char) throw Error("Pinned CharAI runtime missing");
    const m=root.Char.mount(host,{script,skins,width:1280,height:720});
    if(!Number.isFinite(m.duration)||m.duration<=0||m.duration>MAX_DURATION) {m.destroy();throw Error("Duration must be 0–300 seconds");}
    const errors=m.diagnostics.filter(d=>d.severity==="error");
    if(errors.length){m.destroy(); throw Error(errors.map(d=>`line ${d.line}: ${d.message}`).join("\n"));}
    return {duration:m.duration,diagnostics:m.diagnostics,film:m.film,seek(t){
      if(!Number.isFinite(t)||t<0||t>m.duration) throw Error("Time outside scene");
      m.seek(t);return host.innerHTML;
    },destroy(){m.destroy();}};
  }
  const api={compile};
  if(typeof module==="object"&&module.exports) module.exports=api;else root.KvadratCharAI=api;
})(globalThis);
