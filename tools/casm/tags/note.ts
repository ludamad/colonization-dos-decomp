// Annotation-only tags — produce no asm output, only artifact metadata.
// <func> consumes <note> and <see> directly; these registrations suppress
// the "unknown tag" warning if they appear elsewhere.
//
//   <note>free-form description</note>
//   <see><name>get_sorted_pos</name><addr>0x8EA2</addr></see>
//   <param><name>colony_index</name><desc>0-based colony index</desc></param>

import { registerTag } from "../lib/registry.ts";

for (const name of ["note", "see", "param", "local-doc"]) {
  registerTag(name, () => []);
}
