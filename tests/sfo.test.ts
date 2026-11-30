import {test} from "node:test";import assert from "node:assert/strict";import {parseSfo} from "../services/pkg-inspector/sfo.ts";
function fixture(){const b=Buffer.alloc(48);b.writeUInt32LE(0x46535000,0);b.writeUInt32LE(36,8);b.writeUInt32LE(42,12);b.writeUInt32LE(1,16);b.writeUInt16LE(0x204,22);b.writeUInt32LE(6,24);b.writeUInt32LE(6,28);b.write("TITLE\0",36);b.write("Hello\0",42);return b;}
test("bounded SFO text",()=>assert.equal(parseSfo(fixture()).TITLE,"Hello"));
test("reject malformed SFO bounds",()=>{for(const [offset,value] of [[8,0],[12,500],[16,257],[28,1000],[32,0xffffffff]]){const b=fixture();b.writeUInt32LE(value,offset);assert.throws(()=>parseSfo(b));}assert.throws(()=>parseSfo(Buffer.alloc(12)));});
