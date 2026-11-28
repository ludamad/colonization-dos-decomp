import assert from "node:assert/strict";
import { assemble } from "../lib/assemble.ts";

// Regions can reuse local labels from one another and from an ordinary span,
// even when the first region and span have the same name.
const mixed = assemble(`
    db 0xaa
    SPAN first, 0x1
    jmp short .done
    nop
.done:
    nop
    ENDSPAN first
    REGION first, 0x5, 4
    jmp short .done
    nop
.done:
    nop
    ENDREGION first
    REGION second, 0x9, 3
.done:
    nop
    jmp short .done
    ENDREGION second
    db 0xbb
`);
assert.equal(Buffer.from(mixed.bytes).toString("hex"), "aaeb019090eb01909090ebfdbb");
assert.deepEqual(mixed.spans, [{name: "first", start: 1, size: 4, expectedAddr: 1}]);
assert.deepEqual(mixed.regions, [
    {name: "first", start: 5, size: 4, expectedAddr: 5, expectedSize: 4},
    {name: "second", start: 9, size: 3, expectedAddr: 9, expectedSize: 3},
]);
assert.deepEqual(mixed.spanMismatches, []);
assert.deepEqual(mixed.offsetErrors, []);
assert.deepEqual(assemble("nop").regions, []);

const rejects = (source: string, message: RegExp) => assert.throws(() => assemble(source), message);
rejects("REGION r, 0x1, 1\nnop\nENDREGION r", /REGION ADDRESS MISMATCH/);
rejects("REGION r, 0x0, 2\nnop\nENDREGION r", /REGION SIZE MISMATCH/);
rejects("REGION r, 0x0, 1\nnop\nENDREGION s", /ENDREGION without matching REGION/);
rejects("ENDREGION r", /ENDREGION without matching REGION/);
rejects("REGION r, 0x0, 1\nnop", /unterminated REGION/);
rejects("REGION r, 0x0, 1\nnop\nENDREGION r\nREGION r, 0x1, 1\nnop\nENDREGION r", /duplicate REGION/);
rejects("REGION r, 0x0, 1\nREGION s, 0x0, 1\nnop\nENDREGION s\nENDREGION r", /nested REGION or SPAN/);
rejects("SPAN s\nREGION r, 0x0, 1\nnop\nENDREGION r\nENDSPAN s", /nested REGION or SPAN/);
rejects("REGION r, 0x0, 1\nSPAN s\nnop\nENDSPAN s\nENDREGION r", /nested SPAN or REGION/);
rejects("REGION r, 0x0, 1\nENDSPAN r", /ENDSPAN without matching SPAN/);
rejects("SPAN s\nENDREGION s", /ENDREGION without matching REGION/);
rejects("REGION r, 0x0, 1\n.done:\nnop\nENDREGION r\nREGION s, 0x1, 2\njmp short .done\nENDREGION s", /undefined label/);
rejects("REGION r, 0x0, 1\n.done:\nnop\nENDREGION r\njmp short .done", /undefined label/);
rejects("REGION r, 0x0, 1\n.done:\n.done:\nnop\nENDREGION r", /duplicate label/);
for (const source of ["REGION", "REGION r, 0x0", "REGION r, 0, 1", "REGION r, 0x0, 0x1", "REGION r, 0x0, 1 trailing", "REGION bad-name, 0x0, 1", "REGION r, 0x0, -1"]) {
    rejects(source, /REGION requires name, hex image address, decimal size/);
}
rejects("REGION r, 0x0, 0\nENDREGION r", /invalid REGION extent/);
rejects("REGION.r r, 0x0, 1\nnop\nENDREGION r", /invalid REGION directive/);
rejects("ds REGION r, 0x1, 1\nnop\nENDREGION r", /invalid REGION directive/);
rejects("REGION r, 0x0, 1\nnop\nENDREGION.r r", /invalid ENDREGION directive/);
console.log("region assembler: byte-exact independent label scopes and strict extent/structure checks");
