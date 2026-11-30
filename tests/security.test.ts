import {test} from "node:test";import assert from "node:assert/strict";import {digest,token,equal,validName} from "../apps/api/security.ts";
test("tokens and hash comparisons",()=>{const a=token();assert.match(a,/^[a-f0-9]{64}$/);assert.notEqual(a,token());assert.notEqual(a,digest(a));assert(equal(a,a));assert(!equal(a,""));});
test("device names",()=>{assert(validName("Living room PS4"));assert(!validName(""));assert(!validName("x".repeat(81)));assert(!validName("a\nb"));});
