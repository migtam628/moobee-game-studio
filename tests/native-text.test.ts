import {test} from "node:test";import assert from "node:assert/strict";import {nativeText} from "../apps/api/native-text.ts";
test("UTF-8 text is bounded without splitting codepoints and rejects separator controls",()=>{assert.equal(nativeText("Música",4),"Mús");assert.equal(nativeText("a\tb\nc\u202e",20),"a?b?c?");assert.equal(nativeText("n\u0303",2),"ñ");assert.equal(nativeText("日",2),"");});
