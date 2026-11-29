import test from "node:test";
import assert from "node:assert/strict";
import {board, identify, orientation, overHttp, overUsb, pulseThisDial, returningPort}
  from "../assets/web-setup/dial.mjs";

const encode = new TextEncoder();
function fakePort(service) {
  const ops = [];
  let source;
  return {ops, async open() {
    this.readable = new ReadableStream({start(c){ source = c; }});
    this.writable = new WritableStream({write(bytes) {
      const req = JSON.parse(new TextDecoder().decode(bytes).trim().slice(7));
      ops.push(req.op);
      const reply = service(req);
      if (reply === undefined) return;
      const wire = encode.encode("encoder 1\nKNOB/1 " + JSON.stringify({seq:req.seq, ...reply}) + "\n");
      source.enqueue(wire.slice(0, 13)); source.enqueue(wire.slice(13));
    }});
  }, unplug(){ source.close(); }, async close(){ this.closed = true; }};
}
const id = {board, product:"clock", protocol:1, device:"unit-a"};
test("ambiguous USB changes identify no candidate; S3 capacity alone only identifies a candidate", () => {
  assert.equal(returningPort("a",["a","b"],["b"],["b","c"]),"c");
  assert.equal(returningPort("a",["a","b"],["b"],["b","a"]),"a");
  assert.equal(returningPort("b",["a","b"],["b"],["b","c"]),null);
  for (const after of [["c","d"],["b"],["b","c","d"]])
    assert.equal(returningPort("a",["a","b"],["b"],after),null);
  assert.equal(orientation("ESP32", 0), "flip-at-dial");
  assert.equal(orientation("ESP32-S3", 16*1024*1024), "s3-candidate");
  assert.equal(orientation("ESP32-S3", 8*1024*1024), "unconfirmed");
});
test("only the selected identity can pulse; host distinguishes motor absence", async () => {
  let identity = id, motor = true;
  const port = fakePort(({op}) => ({ok:true, result:op==="hello"?identity:{acknowledged:motor}}));
  const usb = await overUsb(port);
  try {
    assert.deepEqual(await identify(usb.request, "clock"),id);
    assert.equal(await pulseThisDial(usb.request,"clock","unit-a"),true);
    motor = false;
    assert.equal(await pulseThisDial(usb.request,"clock","unit-a"),false);
    identity = {...id,device:"unit-b"};
    await assert.rejects(pulseThisDial(usb.request,"clock","unit-a"),/changed/);
    identity = {...id,board:"some-other-board"};
    await assert.rejects(pulseThisDial(usb.request,"clock","unit-a"),/expected/);
    assert.equal(port.ops.filter(op => op==="locate").length,2);
  } finally {await usb.close();}
});
test("phone save is visible over USB and USB forget is visible over phone, secrets stay out of status", async () => {
  const saved = new Map();
  function service({op,args}) {
    if (op === "wifi.save") saved.set(args.ssid,args.password);
    if (op === "wifi.forget") saved.delete(args.ssid);
    return {ok:true,result:op === "status" ? {saved:[...saved.keys()]} : {}};
  }
  const http = overHttp(async (path, init) => {
    assert.equal(path,"/api/setup"); assert.equal(init.method,"POST");
    return Response.json(service(JSON.parse(init.body)));
  });
  const usb = await overUsb(fakePort(service));
  try {
    await http("wifi.save",{ssid:"Test bench",password:"fixture-only"});
    assert.deepEqual(await usb.request("status"),{saved:["Test bench"]});
    await usb.request("wifi.forget",{ssid:"Test bench"});
    assert.deepEqual(await http("status"),{saved:[]});
  } finally {await usb.close();}
});
test("lost acknowledgement closes the port without replaying a save", async () => {
  const port = fakePort(() => undefined);
  const usb = await overUsb(port, 20);
  await assert.rejects(usb.request("wifi.save",{ssid:"test"}),/session ended/);
  await usb.close();
  assert.equal(port.closed,true);
  assert.deepEqual(port.ops,["wifi.save"]);
});

import {readProcessor} from "../assets/web-setup/processor.mjs";
test("explicit ROM check restarts only the chosen port and reads flash geometry only on S3", async () => {
  for (const chip of ["ESP32", "ESP32-S3"]) {
    const selected = {readable:{}}, unused = {readable:{}}, calls = [];
    class Transport {
      constructor(port) {assert.equal(port,selected); assert.notEqual(port,unused);}
      async disconnect() {calls.push("release");}
    }
    class ESPLoader {
      async detectChip(mode) {assert.equal(mode,"default_reset"); this.chip = {CHIP_NAME:chip};}
      async flashSpiAttach() {calls.push("attach");}
      async detectFlashSize() {calls.push("capacity"); return "16MB";}
      async after(mode, stub, script) {assert.equal(mode,"custom_reset"); assert.equal(script,"D0|R1|W150|R0"); calls.push("restart");}
    }
    const info = await readProcessor(selected, {Transport, ESPLoader});
    assert.equal(info.chip,chip);
    assert.equal(info.flash,chip === "ESP32-S3" ? "16MB" : undefined);
    assert.deepEqual(calls, chip === "ESP32-S3" ? ["attach","capacity","restart","release"] : ["restart","release"]);
  }
});
