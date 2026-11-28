// Sign-extension idioms.
//
//   <signext></signext>         →  cbw   (sign-extend AL → AX)
//   <signext-dword></signext-dword>  →  cwd   (sign-extend AX → DX:AX)

import type { TagHandler } from "../lib/registry.ts";
import { registerTag } from "../lib/registry.ts";

const signextHandler: TagHandler = () => [`    cbw`];
const signextDwordHandler: TagHandler = () => [`    cwd`];

registerTag("signext", signextHandler);
registerTag("signext-dword", signextDwordHandler);
