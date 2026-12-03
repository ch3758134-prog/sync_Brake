function runVectors(){
const ok=(v,msg)=>{if(!v)throw Error(msg)};
const crc=a=>{let c=65535;for(const x of a){c^=x<<8;for(let i=0;i<8;i++)c=((c<<1)^((c&32768)?4129:0))&65535}return c};
const enc=a=>{let out=[0],p=0,n=1;for(const x of a){if(x===0){out[p]=n;p=out.length;out.push(0);n=1}else{out.push(x);n++;if(n===255){out[p]=n;p=out.length;out.push(0);n=1}}}out[p]=n;return out};
const dec=a=>{let out=[];for(let i=0;i<a.length;){let n=a[i++];if(n===0||i+n-1>a.length)throw Error("COBS");for(let j=1;j<n;j++){if(!a[i])throw Error("COBS");out.push(a[i++])}if(n!==255&&i<a.length)out.push(0)}return out};
const hex=a=>a.map(x=>x.toString(16).padStart(2,"0")).join("").toUpperCase();
const raw=(type,id,p,version=1,len=p.length)=>{let a=[version,type,id&255,(id>>>8)&255,(id>>>16)&255,(id>>>24)&255,len&255,len>>>8,...p];let c=crc(a);return [...a,c&255,c>>>8]};
const frame=a=>[...enc(a),0];
const check=a=>{let p;try{p=dec(a)}catch{return "COBS"}if(p.length<10||p.length>138)return "LENGTH";let n=p[6]+256*p[7];if(n>128||p.length!==n+10)return "LENGTH";if(crc(p.slice(0,-2))!==p[p.length-2]+256*p[p.length-1])return "CRC";if(p[0]!==1)return "VERSION";if(![224,225].includes(p[1]))return "TYPE";if(p.slice(2,6).every(x=>x===0))return "ID";return "ACCEPT"};
const stream=chunks=>{let buf=[],drop=true,res=[];for(const a of chunks)for(const x of a){if(x===0){if(!drop&&buf.length)res.push(check(buf));drop=false;buf=[]}else if(!drop){if(buf.length===139){res.push("OVERFLOW");drop=true;buf=[]}else buf.push(x)}}return res};
ok(crc([...Array.from("123456789",x=>x.charCodeAt(0))])===0x29b1,"crc check");
let a=raw(224,1,[]),z=raw(224,0x12345678,[0,1,0,255]),m=raw(225,2,Array.from({length:128},(_,i)=>i+1));let broken=[...z];broken[8]^=1;
let cases=[["empty",a,"ACCEPT"],["binary",z,"ACCEPT"],["max_payload",m,"ACCEPT"],["bad_crc",broken,"CRC"],["bad_length",raw(224,1,[1],1,2),"LENGTH"],["bad_version",raw(224,1,[],2),"VERSION"],["unknown_type",raw(16,1,[]),"TYPE"],["zero_id",raw(224,0,[]),"ID"]];
let vectors=cases.map(([name,bytes,expected])=>{let w=frame(bytes);ok(check(w.slice(0,-1))===expected,name);return {name,raw_hex:hex(bytes),wire_hex:hex(w),expected}});
ok(frame(m).length===140,"max");
let fa=frame(a),fz=frame(z);for(let i=0;i<=fz.length;i++){ok(JSON.stringify(stream([[0,...fz.slice(0,i)],fz.slice(i)]))==='["ACCEPT"]',"split")}
let sc=[{name:"coalesced",chunks:[[0,...fa,...fz]],expected:["ACCEPT","ACCEPT"]},{name:"split",chunks:[[0,...fz.slice(0,3)],fz.slice(3)],expected:["ACCEPT"]},{name:"malformed_recovery",chunks:[[0,9,1,0,...fa]],expected:["COBS","ACCEPT"]},{name:"overflow_recovery",chunks:[[0,...Array(140).fill(1),0,...fa]],expected:["OVERFLOW","ACCEPT"]},{name:"resync_on_attach",chunks:[[8,9,0,...fa]],expected:["ACCEPT"]},{name:"empty_delimiters",chunks:[[0,0,0,...fa]],expected:["ACCEPT"]},{name:"crc_recovery",chunks:[[0,...frame(broken),...fa]],expected:["CRC","ACCEPT"]}];
for(const s of sc)ok(JSON.stringify(stream(s.chunks))===JSON.stringify(s.expected),s.name);
return {schema:"BrakeSync-lab-protocol-draft-0.1",crc_check:"29B1",cases:vectors,stream_cases:sc.map(s=>({name:s.name,chunks_hex:s.chunks.map(hex),expected:s.expected})),self_check:{frame_cases:cases.length,stream_cases:sc.length,all_binary_frame_split_positions:fz.length+1,result:"PASS",scope:"reference JS only, no C/App target build or hardware"}};
}
console.log(JSON.stringify(runVectors(),null,2));
