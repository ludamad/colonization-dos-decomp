// This code implements the `-sMODULARIZE` settings by taking the generated
// JS program code (INNER_JS_CODE) and wrapping it in a factory function.

// Single threaded MINIMAL_RUNTIME programs do not need access to
// document.currentScript, so a simple export declaration is enough.
var CreateColonizeNative39 = (() => {
  // When MODULARIZE this JS may be executed later,
  // after document.currentScript is gone, so we save it.
  // In EXPORT_ES6 mode we can just use 'import.meta.url'.
  var _scriptName = globalThis.document?.currentScript?.src;
  return async function(moduleArg = {}) {
    var Module = moduleArg;
// include: shell.js
// include: minimum_runtime_check.js
// end include: minimum_runtime_check.js
// The Module object: Our interface to the outside world. We import
// and export values on it. There are various ways Module can be used:
// 1. Not defined. We create it here
// 2. A function parameter, function(moduleArg) => Promise<Module>
// 3. pre-run appended it, var Module = {}; ..generated code..
// 4. External script tag defines var Module.
// We need to check if Module already exists (e.g. case 3 above).
// Substitution will be replaced with actual code on later stage of the build,
// this way Closure Compiler will not mangle it (e.g. case 4. above).
// Note that if you want to run closure, and also to use Module
// after the generated code, you will need to define   var Module = {};
// before the code. Then that object will be used in the code, and you
// can continue to use Module afterwards as well.

// Determine the runtime environment we are in. You can customize this by
// setting the ENVIRONMENT setting at compile time (see settings.js).

// Attempt to auto-detect the environment
var ENVIRONMENT_IS_WEB = !!globalThis.window;
var ENVIRONMENT_IS_WORKER = !!globalThis.WorkerGlobalScope;
// N.b. Electron.js environment is simultaneously a NODE-environment, but
// also a web environment.
var ENVIRONMENT_IS_NODE = globalThis.process?.versions?.node && globalThis.process?.type != 'renderer';
var ENVIRONMENT_IS_SHELL = !ENVIRONMENT_IS_WEB && !ENVIRONMENT_IS_NODE && !ENVIRONMENT_IS_WORKER;

// --pre-jses are emitted after the Module integration code, so that they can
// refer to Module (if they choose; they can also define Module)


var programArgs = [];
var thisProgram = './this.program';
var quit_ = (status, toThrow) => {
  throw toThrow;
};

if (typeof __filename != 'undefined') { // Node
  _scriptName = __filename;
} else
if (ENVIRONMENT_IS_WORKER) {
  _scriptName = self.location.href;
}

// `/` should be present at the end if `scriptDirectory` is not empty
var scriptDirectory = '';
function locateFile(path) {
  if (Module['locateFile']) {
    return Module['locateFile'](path, scriptDirectory);
  }
  return scriptDirectory + path;
}

// Hooks that are implemented differently in different runtime environments.
var readAsync, readBinary;

if (ENVIRONMENT_IS_NODE) {

  // These modules will usually be used on Node.js. Load them eagerly to avoid
  // the complexity of lazy-loading.
  var fs = require('node:fs');

  scriptDirectory = __dirname + '/';

// include: node_shell_read.js
readBinary = (filename) => {
  // We need to re-wrap `file://` strings to URLs.
  filename = isFileURI(filename) ? new URL(filename) : filename;
  var ret = fs.readFileSync(filename);
  return ret;
};

readAsync = async (filename, binary = true) => {
  // See the comment in the `readBinary` function.
  filename = isFileURI(filename) ? new URL(filename) : filename;
  var ret = fs.readFileSync(filename, binary ? undefined : 'utf8');
  return ret;
};
// end include: node_shell_read.js
  if (process.argv.length > 1) {
    thisProgram = process.argv[1].replace(/\\/g, '/');
  }

  programArgs = process.argv.slice(2);

  quit_ = (status, toThrow) => {
    process.exitCode = status;
    throw toThrow;
  };

} else

// Note that this includes Node.js workers when relevant (pthreads is enabled).
// Node.js workers are detected as a combination of ENVIRONMENT_IS_WORKER and
// ENVIRONMENT_IS_NODE.
if (ENVIRONMENT_IS_WEB || ENVIRONMENT_IS_WORKER) {
  try {
    scriptDirectory = new URL('.', _scriptName).href; // includes trailing slash
  } catch {
    // Must be a `blob:` or `data:` URL (e.g. `blob:http://site.com/etc/etc`), we cannot
    // infer anything from them.
  }

  {
// include: web_or_worker_shell_read.js
if (ENVIRONMENT_IS_WORKER) {
    readBinary = (url) => {
      var xhr = new XMLHttpRequest();
      xhr.open('GET', url, false);
      xhr.responseType = 'arraybuffer';
      xhr.send(null);
      return new Uint8Array(/** @type{!ArrayBuffer} */(xhr.response));
    };
  }

  readAsync = async (url) => {
    // Fetch has some additional restrictions over XHR, like it can't be used on a file:// url.
    // See https://github.com/github/fetch/pull/92#issuecomment-140665932
    // Cordova or Electron apps are typically loaded from a file:// url.
    // So use XHR on webview if URL is a file URL.
    if (isFileURI(url)) {
      return new Promise((resolve, reject) => {
        var xhr = new XMLHttpRequest();
        xhr.open('GET', url, true);
        xhr.responseType = 'arraybuffer';
        xhr.onload = () => {
          if (xhr.status == 200 || (xhr.status == 0 && xhr.response)) { // file URLs can return 0
            resolve(xhr.response);
            return;
          }
          reject(xhr.status);
        };
        xhr.onerror = reject;
        xhr.send(null);
      });
    }
    var response = await fetch(url, { credentials: 'same-origin' });
    if (response.ok) {
      return response.arrayBuffer();
    }
    throw new Error(response.status + ' : ' + response.url);
  };
// end include: web_or_worker_shell_read.js
  }
} else
{
}

var out = console.log.bind(console);
var err = console.error.bind(console);

// end include: shell.js

// include: preamble.js
// === Preamble library stuff ===

// Documentation for the public APIs defined in this file must be updated in:
//    site/source/docs/api_reference/preamble.js.rst
// A prebuilt local version of the documentation is available at:
//    site/build/text/docs/api_reference/preamble.js.txt
// You can also build docs locally as HTML or other formats in site/
// An online HTML version (which may be of a different version of Emscripten)
//    is up at http://kripken.github.io/emscripten-site/docs/api_reference/preamble.js.html

var wasmBinary;

// Wasm globals

//========================================
// Runtime essentials
//========================================

// whether we are quitting the application. no code should run after this.
// set in exit() and abort()
var ABORT = false;

// set by exit() and abort().  Passed to 'onExit' handler.
// NOTE: This is also used as the process return code in shell environments
// but only when noExitRuntime is false.
var EXITSTATUS;

// In STRICT mode, we only define assert() when ASSERTIONS is set.  i.e. we
// don't define it at all in release modes.  This matches the behaviour of
// MINIMAL_RUNTIME.
// TODO(sbc): Make this the default even without STRICT enabled.
/** @type {function(*, string=)} */
function assert(condition, text) {
  if (!condition) {
    // This build was created without ASSERTIONS defined.  `assert()` should not
    // ever be called in this configuration but in case there are callers in
    // the wild leave this simple abort() implementation here for now.
    abort(text);
  }
}

/**
 * Indicates whether filename is delivered via file protocol (as opposed to http/https)
 * @noinline
 */
var isFileURI = (filename) => filename.startsWith('file://');

// include: runtime_common.js
// include: runtime_exceptions.js
// Base Emscripten EH error class
class EmscriptenEH {}

class EmscriptenSjLj extends EmscriptenEH {}

// end include: runtime_exceptions.js
// include: runtime_debug.js
// end include: runtime_debug.js
// Memory management

var runtimeInitialized = false;



// When ALLOW_MEMORY_GROWTH is enabled, the conversion from Wasm
// memory to ArrayBuffer requires some additional logic.
function getMemoryBuffer() {
  return wasmMemory.buffer;
}

function updateMemoryViews() {
  // If we already have a heap that is resizeable/growable buffer we don't
  // need to do anything in updateMemoryViews.
  if (HEAP8?.buffer?.resizable) return;
  var b = getMemoryBuffer();
  HEAP8 = new Int8Array(b);
  HEAP16 = new Int16Array(b);
  HEAPU8 = new Uint8Array(b);
  HEAPU16 = new Uint16Array(b);
  HEAP32 = new Int32Array(b);
  HEAPU32 = new Uint32Array(b);
  HEAPF32 = new Float32Array(b);
  HEAPF64 = new Float64Array(b);
  HEAP64 = new BigInt64Array(b);
  
}

// include: memoryprofiler.js
// end include: memoryprofiler.js
// end include: runtime_common.js
function preRun() {
  var preRun = Module['preRun'];
  if (preRun) {
    if (typeof preRun == 'function') preRun = [preRun];
    onPreRuns.push(...preRun);
  }
  // Begin ATPRERUNS hooks
  callRuntimeCallbacks(onPreRuns);
  // End ATPRERUNS hooks
}

function initRuntime() {
  runtimeInitialized = true;

  // Begin ATINITS hooks
  if (!Module['noFSInit'] && !FS.initialized) FS.init();
TTY.init();
  // End ATINITS hooks

  wasmExports['__wasm_call_ctors']();

  // Begin ATPOSTCTORS hooks
  FS.ignorePermissions = false;
  // End ATPOSTCTORS hooks

}

function postRun() {

  var postRun = Module['postRun'];
  if (postRun) {
    if (typeof postRun == 'function') postRun = [postRun];
    onPostRuns.push(...postRun);
  }

  // Begin ATPOSTRUNS hooks
  callRuntimeCallbacks(onPostRuns);
  // End ATPOSTRUNS hooks
}

/**
 * @param {string|number=} what
 */
function abort(what) {
  Module['onAbort']?.(what);

  what = `Aborted(${what})`;
  // TODO(sbc): Should we remove printing and leave it up to whoever
  // catches the exception?
  err(what);

  ABORT = true;

  what += '. Build with -sASSERTIONS for more info.';

  // Use a wasm runtime error, because a JS error might be seen as a foreign
  // exception, which means we'd run destructors on it. We need the error to
  // simply make the program stop.
  // FIXME This approach does not work in Wasm EH because it currently does not assume
  // all RuntimeErrors are from traps; it decides whether a RuntimeError is from
  // a trap or not based on a hidden field within the object. So at the moment
  // we don't have a way of throwing a wasm trap from JS. TODO Make a JS API that
  // allows this in the wasm spec.

  // Suppress closure compiler warning here. Closure compiler's builtin extern
  // definition for WebAssembly.RuntimeError claims it takes no arguments even
  // though it can.
  // TODO(https://github.com/google/closure-compiler/pull/3913): Remove if/when upstream closure gets fixed.
  /** @suppress {checkTypes} */
  var e = new WebAssembly.RuntimeError(what);

  // Throw the error whether or not MODULARIZE is set because abort is used
  // in code paths apart from instantiation where an exception is expected
  // to be thrown when abort is called.
  throw e;
}

var wasmBinaryFile;

function findWasmBinary() {
  return locateFile('colonize_native39.wasm');
}

function getBinarySync(file) {
  if (readBinary) {
    return readBinary(file);
  }
  // Throwing a plain string here, even though it not normally advisable since
  // this gets turning into an `abort` in instantiateArrayBuffer.
  throw 'both async and sync fetching of the wasm failed';
}

async function getWasmBinary(binaryFile) {
  // If we don't have the binary yet, load it asynchronously using readAsync.
  if (!wasmBinary) {
    // Fetch the binary using readAsync
    try {
      var response = await readAsync(binaryFile);
      return new Uint8Array(response);
    } catch {
      // Fall back to getBinarySync below;
    }
  }

  // Otherwise, getBinarySync should be able to get it synchronously
  return getBinarySync(binaryFile);
}

async function instantiateArrayBuffer(binaryFile, imports) {
  try {
    var binary = await getWasmBinary(binaryFile);
    var instance = await WebAssembly.instantiate(binary, imports);
    return instance;
  } catch (reason) {
    err(`failed to asynchronously prepare wasm: ${reason}`);

    abort(reason);
  }
}

async function instantiateAsync(binary, binaryFile, imports) {
  if (!binary
      // Don't use streaming for file:// delivered objects in a webview, fetch them synchronously.
      && !isFileURI(binaryFile)
      // Avoid instantiateStreaming() on Node.js environment for now, as while
      // Node.js v18.1.0 implements it, it does not have a full fetch()
      // implementation yet.
      //
      // Reference:
      //   https://github.com/emscripten-core/emscripten/pull/16917
      && !ENVIRONMENT_IS_NODE
     ) {
    try {
      var response = fetch(binaryFile, { credentials: 'same-origin' });
      var instantiationResult = await WebAssembly.instantiateStreaming(response, imports);
      return instantiationResult;
    } catch (reason) {
      // We expect the most common failure cause to be a bad MIME type for the binary,
      // in which case falling back to ArrayBuffer instantiation should work.
      err(`wasm streaming compile failed: ${reason}`);
      err('falling back to ArrayBuffer instantiation');
      // fall back of instantiateArrayBuffer below
    };
  }
  return instantiateArrayBuffer(binaryFile, imports);
}

function getWasmImports() {
  // prepare imports
  var imports = {
    'env': wasmImports,
    'wasi_snapshot_preview1': wasmImports,
  };
  return imports;
}

// Create the wasm instance.
// Receives the wasm imports, returns the exports.
async function createWasm() {
  // Load the wasm module and create an instance of using native support in the JS engine.
  // handle a generated wasm instance, receiving its exports and
  // performing other necessary setup
  function receiveInstance(instance) {
    wasmExports = instance.exports;

    wasmExports = Asyncify.instrumentWasmExports(wasmExports);

    assignWasmExports(wasmExports);

    updateMemoryViews();

    return wasmExports;
  }

  // Prefer streaming instantiation if available.
  function receiveInstantiationResult(result) {
    // 'result' is a ResultObject object which has both the module and instance.
    // receiveInstance() will swap in the exports (to Module.asm) so they can be called
    // TODO: Due to Closure regression https://github.com/google/closure-compiler/issues/3193, the above line no longer optimizes out down to the following line.
    // When the regression is fixed, can restore the above PTHREADS-enabled path.
    return receiveInstance(result['instance']);
  }

  var info = getWasmImports();

  // User shell pages can write their own Module.instantiateWasm = function(imports, successCallback) callback
  // to manually instantiate the Wasm module themselves. This allows pages to
  // run the instantiation parallel to any other async startup actions they are
  // performing.
  // Also pthreads and wasm workers initialize the wasm instance through this
  // path.
  var instantiateWasm = Module['instantiateWasm'];
  if (instantiateWasm) {
    return new Promise((resolve) => {
        instantiateWasm(info, (inst) => resolve(receiveInstance(inst)));
    });
  }

  wasmBinaryFile ??= findWasmBinary();
  var result = await instantiateAsync(wasmBinary, wasmBinaryFile, info);
  var exports = receiveInstantiationResult(result);
  return exports;
}

// end include: preamble.js

// Begin JS library code


  class ExitStatus {
      name = 'ExitStatus';
      constructor(status) {
        this.message = `Program terminated with exit(${status})`;
        this.status = status;
      }
    }

  /** @type {!Int8Array} */
  var HEAP8;

  var callRuntimeCallbacks = (callbacks) => {
      while (callbacks.length > 0) {
        // Pass the module as the first argument.
        callbacks.shift()(Module);
      }
    };
  var onPostRuns = [];
  var addOnPostRun = (cb) => onPostRuns.push(cb);

  var onPreRuns = [];
  var addOnPreRun = (cb) => onPreRuns.push(cb);


  var dynCalls = {
  };
  var dynCallLegacy = (sig, ptr, args) => {
      sig = sig.replace(/p/g, 'i')
      var f = dynCalls[sig];
      return f(ptr, ...args);
    };
  var dynCall = (sig, ptr, args = [], promising = false) => {
      var rtn = dynCallLegacy(sig, ptr, args);
  
      function convert(rtn) {
        return rtn;
      }
  
      return convert(rtn);
    };

  var noExitRuntime = true;

  var stackRestore = (val) => __emscripten_stack_restore(val);

  var stackSave = () => _emscripten_stack_get_current();

  

  var ___call_sighandler = (fp, sig) => ((a1) => dynCall_vi(fp, a1))(sig);

  /** @type {!Int32Array} */
  var HEAP32;
  var syscallGetVarargI = () => {
      // the `+` prepended here is necessary to convince the JSCompiler that varargs is indeed a number.
      var ret = HEAP32[((+SYSCALLS.varargs)>>2)];
      SYSCALLS.varargs += 4;
      return ret;
    };
  var syscallGetVarargP = syscallGetVarargI;
  
  
  var PATH = {
  isAbs:(path) => path.charAt(0) === '/',
  splitPath:(filename) => {
        var splitPathRe = /^(\/?|)([\s\S]*?)((?:\.{1,2}|[^\/]+?|)(\.[^.\/]*|))(?:[\/]*)$/;
        return splitPathRe.exec(filename).slice(1);
      },
  normalizeArray:(parts, allowAboveRoot) => {
        // if the path tries to go above the root, `up` ends up > 0
        var up = 0;
        for (var i = parts.length - 1; i >= 0; i--) {
          var last = parts[i];
          if (last === '.') {
            parts.splice(i, 1);
          } else if (last === '..') {
            parts.splice(i, 1);
            up++;
          } else if (up) {
            parts.splice(i, 1);
            up--;
          }
        }
        // if the path is allowed to go above the root, restore leading ..s
        if (allowAboveRoot) {
          for (; up; up--) {
            parts.unshift('..');
          }
        }
        return parts;
      },
  normalize:(path) => {
        var isAbsolute = PATH.isAbs(path),
            trailingSlash = path.slice(-1) === '/';
        // Normalize the path
        path = PATH.normalizeArray(path.split('/').filter((p) => !!p), !isAbsolute).join('/');
        if (!path && !isAbsolute) {
          path = '.';
        }
        if (path && trailingSlash) {
          path += '/';
        }
        return (isAbsolute ? '/' : '') + path;
      },
  dirname:(path) => {
        var result = PATH.splitPath(path),
            root = result[0],
            dir = result[1];
        if (!root && !dir) {
          // No dirname whatsoever
          return '.';
        }
        if (dir) {
          // It has a dirname, strip trailing slash
          dir = dir.slice(0, -1);
        }
        return root + dir;
      },
  basename:(path) => path && path.match(/([^\/]+|\/)\/*$/)[1],
join:(...paths) => PATH.normalize(paths.join('/')),
join2:(l, r) => PATH.normalize(l + '/' + r),
};

var initRandomFill = () => {
    // This block is not needed on v19+ since crypto.getRandomValues is builtin
    if (ENVIRONMENT_IS_NODE) {
      var nodeCrypto = require('node:crypto');
      return (view) => (nodeCrypto.randomFillSync(view), 0);
    }

    return (view) => (crypto.getRandomValues(view), 0);
  };
var randomFill = (view) => (randomFill = initRandomFill())(view);



var PATH_FS = {
resolve:(...args) => {
      var resolvedPath = '',
        resolvedAbsolute = false;
      for (var i = args.length - 1; i >= -1 && !resolvedAbsolute; i--) {
        var path = (i >= 0) ? args[i] : FS.cwd();
        // Skip empty and invalid entries
        if (typeof path != 'string') {
          throw new TypeError('Arguments to path.resolve must be strings');
        } else if (!path) {
          return ''; // an invalid portion invalidates the whole thing
        }
        resolvedPath = path + '/' + resolvedPath;
        resolvedAbsolute = PATH.isAbs(path);
      }
      // At this point the path should be resolved to a full absolute path, but
      // handle relative paths to be safe (might happen when process.cwd() fails)
      resolvedPath = PATH.normalizeArray(resolvedPath.split('/').filter((p) => !!p), !resolvedAbsolute).join('/');
      return ((resolvedAbsolute ? '/' : '') + resolvedPath) || '.';
    },
relative:(from, to) => {
      from = PATH_FS.resolve(from).slice(1);
      to = PATH_FS.resolve(to).slice(1);
      function trim(arr) {
        var start = 0;
        for (; start < arr.length; start++) {
          if (arr[start] !== '') break;
        }
        var end = arr.length - 1;
        for (; end >= 0; end--) {
          if (arr[end] !== '') break;
        }
        if (start > end) return [];
        return arr.slice(start, end - start + 1);
      }
      var fromParts = trim(from.split('/'));
      var toParts = trim(to.split('/'));
      var length = Math.min(fromParts.length, toParts.length);
      var samePartsLength = length;
      for (var i = 0; i < length; i++) {
        if (fromParts[i] !== toParts[i]) {
          samePartsLength = i;
          break;
        }
      }
      var outputParts = [];
      for (var i = samePartsLength; i < fromParts.length; i++) {
        outputParts.push('..');
      }
      outputParts = outputParts.concat(toParts.slice(samePartsLength));
      return outputParts.join('/');
    },
};


var UTF8Decoder = globalThis.TextDecoder && new TextDecoder();


  /**
   * heapOrArray is either a regular array, or a JavaScript typed array view.
   * @param {number} idx
   * @param {number=} maxBytesToRead
   * @param {boolean=} ignoreNul
   * @return {number}
   */
  var findStringEnd = (heapOrArray, idx, maxBytesToRead, ignoreNul) => {
      var maxIdx = idx + maxBytesToRead;
      if (ignoreNul) return maxIdx;
      // TextDecoder needs to know the byte length in advance, it doesn't stop on
      // null terminator by itself.
      // As a tiny code save trick, compare idx against maxIdx using a negation,
      // so that maxBytesToRead=undefined/NaN means Infinity.
      while (heapOrArray[idx] && !(idx >= maxIdx)) ++idx;
      return idx;
    };
  
    /**
   * Given a pointer 'idx' to a null-terminated UTF8-encoded string in the given
   * array that contains uint8 values, returns a copy of that string as a
   * Javascript String object.
   * heapOrArray is either a regular array, or a JavaScript typed array view.
   * @param {number=} idx
   * @param {number=} maxBytesToRead
   * @param {boolean=} ignoreNul - If true, the function will not stop on a NUL character.
   * @return {string}
   */
  var UTF8ArrayToString = (heapOrArray, idx = 0, maxBytesToRead, ignoreNul) => {
  
      var endPtr = findStringEnd(heapOrArray, idx, maxBytesToRead, ignoreNul);
  
      // When using conditional TextDecoder, skip it for short strings as the overhead of the native call is not worth it.
      if (endPtr - idx > 16 && heapOrArray.buffer && UTF8Decoder) {
        return UTF8Decoder.decode(heapOrArray.subarray(idx, endPtr));
      }
      var str = '';
      while (idx < endPtr) {
        // For UTF8 byte structure, see:
        // http://en.wikipedia.org/wiki/UTF-8#Description
        // https://www.ietf.org/rfc/rfc2279.txt
        // https://tools.ietf.org/html/rfc3629
        var u0 = heapOrArray[idx++];
        if (!(u0 & 0x80)) { str += String.fromCharCode(u0); continue; }
        var u1 = heapOrArray[idx++] & 63;
        if ((u0 & 0xE0) == 0xC0) { str += String.fromCharCode(((u0 & 31) << 6) | u1); continue; }
        var u2 = heapOrArray[idx++] & 63;
        if ((u0 & 0xF0) == 0xE0) {
          u0 = ((u0 & 15) << 12) | (u1 << 6) | u2;
        } else {
          u0 = ((u0 & 7) << 18) | (u1 << 12) | (u2 << 6) | (heapOrArray[idx++] & 63);
        }
  
        if (u0 < 0x10000) {
          str += String.fromCharCode(u0);
        } else {
          var ch = u0 - 0x10000;
          str += String.fromCharCode(0xD800 | (ch >> 10), 0xDC00 | (ch & 0x3FF));
        }
      }
      return str;
    };
  
  var FS_stdin_getChar_buffer = [];
  
  var lengthBytesUTF8 = (str) => {
      var len = 0;
      for (var i = 0; i < str.length; ++i) {
        // Gotcha: charCodeAt returns a 16-bit word that is a UTF-16 encoded code
        // unit, not a Unicode code point of the character! So decode
        // UTF16->UTF32->UTF8.
        // See http://unicode.org/faq/utf_bom.html#utf16-3
        var c = str.charCodeAt(i); // possibly a lead surrogate
        if (c <= 0x7F) {
          len++;
        } else if (c <= 0x7FF) {
          len += 2;
        } else if (c >= 0xD800 && c <= 0xDFFF) {
          len += 4; ++i;
        } else {
          len += 3;
        }
      }
      return len;
    };
  
  var stringToUTF8Array = (str, heap, outIdx, maxBytesToWrite) => {
      // Parameter maxBytesToWrite is not optional. Negative values, 0, null,
      // undefined and false each don't write out any bytes.
      if (!(maxBytesToWrite > 0))
        return 0;
  
      var startIdx = outIdx;
      var endIdx = outIdx + maxBytesToWrite - 1; // -1 for string null terminator.
      for (var i = 0; i < str.length; ++i) {
        // For UTF8 byte structure, see http://en.wikipedia.org/wiki/UTF-8#Description
        // and https://www.ietf.org/rfc/rfc2279.txt
        // and https://tools.ietf.org/html/rfc3629
        var u = str.codePointAt(i);
        if (u <= 0x7F) {
          if (outIdx >= endIdx) break;
          heap[outIdx++] = u;
        } else if (u <= 0x7FF) {
          if (outIdx + 1 >= endIdx) break;
          heap[outIdx++] = 0xC0 | (u >> 6);
          heap[outIdx++] = 0x80 | (u & 63);
        } else if (u <= 0xFFFF) {
          if (outIdx + 2 >= endIdx) break;
          heap[outIdx++] = 0xE0 | (u >> 12);
          heap[outIdx++] = 0x80 | ((u >> 6) & 63);
          heap[outIdx++] = 0x80 | (u & 63);
        } else {
          if (outIdx + 3 >= endIdx) break;
          heap[outIdx++] = 0xF0 | (u >> 18);
          heap[outIdx++] = 0x80 | ((u >> 12) & 63);
          heap[outIdx++] = 0x80 | ((u >> 6) & 63);
          heap[outIdx++] = 0x80 | (u & 63);
          // Gotcha: if codePoint is over 0xFFFF, it is represented as a surrogate pair in UTF-16.
          // We need to manually skip over the second code unit for correct iteration.
          i++;
        }
      }
      // Null-terminate the pointer to the buffer.
      heap[outIdx] = 0;
      return outIdx - startIdx;
    };
  /** @type {function(string, boolean=, number=)} */
  var intArrayFromString = (stringy, dontAddNull, length) => {
      var len = length > 0 ? length : lengthBytesUTF8(stringy)+1;
      var u8array = new Array(len);
      var numBytesWritten = stringToUTF8Array(stringy, u8array, 0, u8array.length);
      if (dontAddNull) u8array.length = numBytesWritten;
      return u8array;
    };
  var FS_stdin_getChar = () => {
      if (!FS_stdin_getChar_buffer.length) {
        var result = null;
        if (ENVIRONMENT_IS_NODE) {
          // we will read data by chunks of BUFSIZE
          var BUFSIZE = 256;
          var buf = Buffer.alloc(BUFSIZE);
          var bytesRead = 0;
  
          // For some reason we must suppress a closure warning here, even though
          // fd definitely exists on process.stdin, and is even the proper way to
          // get the fd of stdin,
          // https://github.com/nodejs/help/issues/2136#issuecomment-523649904
          // This started to happen after moving this logic out of library_tty.js,
          // so it is related to the surrounding code in some unclear manner.
          /** @suppress {missingProperties} */
          var fd = process.stdin.fd;
  
          try {
            bytesRead = fs.readSync(fd, buf, 0, BUFSIZE);
          } catch(e) {
            // Cross-platform differences: on Windows, reading EOF throws an
            // exception, but on other OSes, reading EOF returns 0. Uniformize
            // behavior by treating the EOF exception to return 0.
            if (e.toString().includes('EOF')) bytesRead = 0;
            else throw e;
          }
  
          if (bytesRead > 0) {
            result = buf.slice(0, bytesRead).toString('utf-8');
          }
        } else
        if (globalThis.window?.prompt) {
          // Browser.
          result = window.prompt('Input: ');  // returns null on cancel
          if (result !== null) {
            result += '\n';
          }
        } else
        {}
        if (!result) {
          return null;
        }
        FS_stdin_getChar_buffer = intArrayFromString(result, true);
      }
      return FS_stdin_getChar_buffer.shift();
    };
  var TTY = {
  ttys:[],
  init() {
        // https://github.com/emscripten-core/emscripten/pull/1555
        // if (ENVIRONMENT_IS_NODE) {
        //   // currently, FS.init does not distinguish if process.stdin is a file or TTY
        //   // device, it always assumes it's a TTY device. because of this, we're forcing
        //   // process.stdin to UTF8 encoding to at least make stdin reading compatible
        //   // with text files until FS.init can be refactored.
        //   process.stdin.setEncoding('utf8');
        // }
      },
  shutdown() {
        // https://github.com/emscripten-core/emscripten/pull/1555
        // if (ENVIRONMENT_IS_NODE) {
        //   // inolen: any idea as to why node -e 'process.stdin.read()' wouldn't exit immediately (with process.stdin being a tty)?
        //   // isaacs: because now it's reading from the stream, you've expressed interest in it, so that read() kicks off a _read() which creates a ReadReq operation
        //   // inolen: I thought read() in that case was a synchronous operation that just grabbed some amount of buffered data if it exists?
        //   // isaacs: it is. but it also triggers a _read() call, which calls readStart() on the handle
        //   // isaacs: do process.stdin.pause() and i'd think it'd probably close the pending call
        //   process.stdin.pause();
        // }
      },
  register(dev, ops) {
        TTY.ttys[dev] = { input: [], output: [], ops: ops };
        FS.registerDevice(dev, TTY.stream_ops);
      },
  stream_ops:{
  open(stream) {
          var tty = TTY.ttys[stream.node.rdev];
          if (!tty) {
            throw new FS.ErrnoError(43);
          }
          stream.tty = tty;
          stream.seekable = false;
        },
  close(stream) {
          // flush any pending line data
          stream.tty.ops.fsync(stream.tty);
        },
  fsync(stream) {
          stream.tty.ops.fsync(stream.tty);
        },
  read(stream, buffer, offset, length, pos /* ignored */) {
          if (!stream.tty || !stream.tty.ops.get_char) {
            throw new FS.ErrnoError(60);
          }
          var bytesRead = 0;
          for (var i = 0; i < length; i++) {
            var result;
            try {
              result = stream.tty.ops.get_char(stream.tty);
            } catch (e) {
              throw new FS.ErrnoError(29);
            }
            if (result === undefined && !bytesRead) {
              throw new FS.ErrnoError(6);
            }
            if (result === null || result === undefined) break;
            bytesRead++;
            buffer[offset+i] = result;
          }
          if (bytesRead) {
            stream.node.atime = Date.now();
          }
          return bytesRead;
        },
  write(stream, buffer, offset, length, pos) {
          if (!stream.tty || !stream.tty.ops.put_char) {
            throw new FS.ErrnoError(60);
          }
          try {
            for (var i = 0; i < length; i++) {
              stream.tty.ops.put_char(stream.tty, buffer[offset+i]);
            }
          } catch (e) {
            throw new FS.ErrnoError(29);
          }
          if (length) {
            stream.node.mtime = stream.node.ctime = Date.now();
          }
          return i;
        },
  },
  default_tty_ops:{
  get_char(tty) {
          return FS_stdin_getChar();
        },
  put_char(tty, val) {
          if (val === null || val === 10) {
            out(UTF8ArrayToString(tty.output));
            tty.output = [];
          } else {
            if (val != 0) tty.output.push(val); // val == 0 would cut text output off in the middle.
          }
        },
  fsync(tty) {
          if (tty.output?.length > 0) {
            out(UTF8ArrayToString(tty.output));
            tty.output = [];
          }
        },
  ioctl_tcgets(tty) {
          // typical setting
          return {
            c_iflag: 25856,
            c_oflag: 5,
            c_cflag: 191,
            c_lflag: 35387,
            c_cc: [
              0x03, 0x1c, 0x7f, 0x15, 0x04, 0x00, 0x01, 0x00, 0x11, 0x13, 0x1a, 0x00,
              0x12, 0x0f, 0x17, 0x16, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
              0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            ]
          };
        },
  ioctl_tcsets(tty, optional_actions, data) {
          // currently just ignore
          return 0;
        },
  ioctl_tiocgwinsz(tty) {
          return [24, 80];
        },
  },
  default_tty1_ops:{
  put_char(tty, val) {
          if (val === null || val === 10) {
            err(UTF8ArrayToString(tty.output));
            tty.output = [];
          } else {
            if (val != 0) tty.output.push(val);
          }
        },
  fsync(tty) {
          if (tty.output?.length > 0) {
            err(UTF8ArrayToString(tty.output));
            tty.output = [];
          }
        },
  },
  };
  
  
  var mmapAlloc = (size) => {
      abort();
    };
  
  var MEMFS = {
  ops_table:null,
  mount(mount) {
        return MEMFS.createNode(null, '/', 16895, 0);
      },
  createNode(parent, name, mode, dev) {
        if (FS.isBlkdev(mode) || FS.isFIFO(mode)) {
          // not supported
          throw new FS.ErrnoError(63);
        }
        MEMFS.ops_table ||= {
          dir: {
            node: {
              getattr: MEMFS.node_ops.getattr,
              setattr: MEMFS.node_ops.setattr,
              lookup: MEMFS.node_ops.lookup,
              mknod: MEMFS.node_ops.mknod,
              rename: MEMFS.node_ops.rename,
              unlink: MEMFS.node_ops.unlink,
              rmdir: MEMFS.node_ops.rmdir,
              readdir: MEMFS.node_ops.readdir,
              symlink: MEMFS.node_ops.symlink
            },
            stream: {
              llseek: MEMFS.stream_ops.llseek
            }
          },
          file: {
            node: {
              getattr: MEMFS.node_ops.getattr,
              setattr: MEMFS.node_ops.setattr
            },
            stream: {
              llseek: MEMFS.stream_ops.llseek,
              read: MEMFS.stream_ops.read,
              write: MEMFS.stream_ops.write,
              mmap: MEMFS.stream_ops.mmap,
              msync: MEMFS.stream_ops.msync
            }
          },
          link: {
            node: {
              getattr: MEMFS.node_ops.getattr,
              setattr: MEMFS.node_ops.setattr,
              readlink: MEMFS.node_ops.readlink
            },
            stream: {}
          },
          chrdev: {
            node: {
              getattr: MEMFS.node_ops.getattr,
              setattr: MEMFS.node_ops.setattr
            },
            stream: FS.chrdev_stream_ops
          }
        };
        var node = FS.createNode(parent, name, mode, dev);
        if (FS.isDir(node.mode)) {
          node.node_ops = MEMFS.ops_table.dir.node;
          node.stream_ops = MEMFS.ops_table.dir.stream;
          node.contents = {};
        } else if (FS.isFile(node.mode)) {
          node.node_ops = MEMFS.ops_table.file.node;
          node.stream_ops = MEMFS.ops_table.file.stream;
          // The actual number of bytes used in the typed array, as opposed to
          // contents.length which gives the whole capacity.
          node.usedBytes = 0;
          // The byte data of the file is stored in a typed array.
          // Note: typed arrays are not resizable like normal JS arrays are, so
          // there is a small penalty involved for appending file writes that
          // continuously grow a file similar to std::vector capacity vs used.
          node.contents = MEMFS.emptyFileContents ??= new Uint8Array(0);
        } else if (FS.isLink(node.mode)) {
          node.node_ops = MEMFS.ops_table.link.node;
          node.stream_ops = MEMFS.ops_table.link.stream;
        } else if (FS.isChrdev(node.mode)) {
          node.node_ops = MEMFS.ops_table.chrdev.node;
          node.stream_ops = MEMFS.ops_table.chrdev.stream;
        }
        node.atime = node.mtime = node.ctime = Date.now();
        // add the new node to the parent
        if (parent) {
          parent.contents[name] = node;
          parent.atime = parent.mtime = parent.ctime = node.atime;
        }
        return node;
      },
  getFileDataAsTypedArray(node) {
        return node.contents.subarray(0, node.usedBytes); // Make sure to not return excess unused bytes.
      },
  expandFileStorage(node, newCapacity) {
        var prevCapacity = node.contents.length;
        if (prevCapacity >= newCapacity) return; // No need to expand, the storage was already large enough.
        // Don't expand strictly to the given requested limit if it's only a very
        // small increase, but instead geometrically grow capacity.
        // For small filesizes (<1MB), perform size*2 geometric increase, but for
        // large sizes, do a much more conservative size*1.125 increase to avoid
        // overshooting the allocation cap by a very large margin.
        var CAPACITY_DOUBLING_MAX = 1024 * 1024;
        newCapacity = Math.max(newCapacity, (prevCapacity * (prevCapacity < CAPACITY_DOUBLING_MAX ? 2.0 : 1.125)) >>> 0);
        if (prevCapacity) newCapacity = Math.max(newCapacity, 256); // At minimum allocate 256b for each file when expanding.
        var oldContents = MEMFS.getFileDataAsTypedArray(node);
        node.contents = new Uint8Array(newCapacity); // Allocate new storage.
        node.contents.set(oldContents);
      },
  resizeFileStorage(node, newSize) {
        if (node.usedBytes == newSize) return;
        var oldContents = node.contents;
        node.contents = new Uint8Array(newSize); // Allocate new storage.
        node.contents.set(oldContents.subarray(0, Math.min(newSize, node.usedBytes))); // Copy old data over to the new storage.
        node.usedBytes = newSize;
      },
  node_ops:{
  getattr(node) {
          var attr = {};
          // device numbers reuse inode numbers.
          attr.dev = FS.isChrdev(node.mode) ? node.id : 1;
          attr.ino = node.id;
          attr.mode = node.mode;
          attr.nlink = 1;
          attr.uid = 0;
          attr.gid = 0;
          attr.rdev = node.rdev;
          if (FS.isDir(node.mode)) {
            attr.size = 4096;
          } else if (FS.isFile(node.mode)) {
            attr.size = node.usedBytes;
          } else if (FS.isLink(node.mode)) {
            attr.size = node.link.length;
          } else {
            attr.size = 0;
          }
          attr.atime = new Date(node.atime);
          attr.mtime = new Date(node.mtime);
          attr.ctime = new Date(node.ctime);
          // NOTE: In our implementation, st_blocks = Math.ceil(st_size/st_blksize),
          //       but this is not required by the standard.
          attr.blksize = 4096;
          attr.blocks = Math.ceil(attr.size / attr.blksize);
          return attr;
        },
  setattr(node, attr) {
          for (const key of ['mode', 'atime', 'mtime', 'ctime']) {
            if (attr[key] != null) {
              node[key] = attr[key];
            }
          }
          if (attr.size !== undefined) {
            MEMFS.resizeFileStorage(node, attr.size);
          }
        },
  lookup(parent, name) {
          // This error may happen quite a bit. To avoid overhead we reuse it (and
          // suffer a lack of stack info).
          if (!MEMFS.doesNotExistError) {
            MEMFS.doesNotExistError = new FS.ErrnoError(44);
            /** @suppress {checkTypes} */
            MEMFS.doesNotExistError.stack = '<generic error, no stack>';
          }
          throw MEMFS.doesNotExistError;
        },
  mknod(parent, name, mode, dev) {
          return MEMFS.createNode(parent, name, mode, dev);
        },
  rename(old_node, new_dir, new_name) {
          var new_node;
          try {
            new_node = FS.lookupNode(new_dir, new_name);
          } catch (e) {}
          if (new_node) {
            if (FS.isDir(old_node.mode)) {
              // if we're overwriting a directory at new_name, make sure it's empty.
              for (var i in new_node.contents) {
                throw new FS.ErrnoError(55);
              }
            }
            FS.hashRemoveNode(new_node);
          }
          // do the internal rewiring
          delete old_node.parent.contents[old_node.name];
          new_dir.contents[new_name] = old_node;
          old_node.name = new_name;
          new_dir.ctime = new_dir.mtime = old_node.parent.ctime = old_node.parent.mtime = Date.now();
        },
  unlink(parent, name) {
          delete parent.contents[name];
          parent.ctime = parent.mtime = Date.now();
        },
  rmdir(parent, name) {
          var node = FS.lookupNode(parent, name);
          for (var i in node.contents) {
            throw new FS.ErrnoError(55);
          }
          delete parent.contents[name];
          parent.ctime = parent.mtime = Date.now();
        },
  readdir(node) {
          return ['.', '..', ...Object.keys(node.contents)];
        },
  symlink(parent, newname, oldpath) {
          var node = MEMFS.createNode(parent, newname, 0o777 | 40960, 0);
          node.link = oldpath;
          return node;
        },
  readlink(node) {
          if (!FS.isLink(node.mode)) {
            throw new FS.ErrnoError(28);
          }
          return node.link;
        },
  },
  stream_ops:{
  read(stream, buffer, offset, length, position) {
          var contents = stream.node.contents;
          if (position >= stream.node.usedBytes) return 0;
          var size = Math.min(stream.node.usedBytes - position, length);
          buffer.set(contents.subarray(position, position + size), offset);
          return size;
        },
  write(stream, buffer, offset, length, position, canOwn) {
          // If the buffer is located in main memory (HEAP), and if
          // memory can grow, we can't hold on to references of the
          // memory buffer, as they may get invalidated. That means we
          // need to copy its contents.
          if (buffer.buffer === HEAP8.buffer) {
            canOwn = false;
          }
  
          if (!length) return 0;
          var node = stream.node;
          node.mtime = node.ctime = Date.now();
  
          if (canOwn) {
            node.contents = buffer.subarray(offset, offset + length);
            node.usedBytes = length;
          } else if (!node.usedBytes && !position) { // If this is a simple first write to an empty file, do a fast set since we don't need to care about old data.
            node.contents = buffer.slice(offset, offset + length);
            node.usedBytes = length;
          } else {
            MEMFS.expandFileStorage(node, position+length);
            // Use typed array write which is available.
            node.contents.set(buffer.subarray(offset, offset + length), position);
            node.usedBytes = Math.max(node.usedBytes, position + length);
          }
          return length;
        },
  llseek(stream, offset, whence) {
          var position = offset;
          if (whence === 1) {
            position += stream.position;
          } else if (whence === 2) {
            if (FS.isFile(stream.node.mode)) {
              position += stream.node.usedBytes;
            }
          }
          if (position < 0) {
            throw new FS.ErrnoError(28);
          }
          return position;
        },
  mmap(stream, length, position, prot, flags) {
          if (!FS.isFile(stream.node.mode)) {
            throw new FS.ErrnoError(43);
          }
          var ptr;
          var allocated;
          var contents = stream.node.contents;
          // Only make a new copy when MAP_PRIVATE is specified.
          if (!(flags & 2) && contents.buffer === HEAP8.buffer) {
            // We can't emulate MAP_SHARED when the file is not backed by the
            // buffer we're mapping to (e.g. the HEAP buffer).
            allocated = false;
            ptr = contents.byteOffset;
          } else {
            allocated = true;
            ptr = mmapAlloc(length);
            if (!ptr) {
              throw new FS.ErrnoError(48);
            }
            if (contents) {
              // Try to avoid unnecessary slices.
              if (position > 0 || position + length < contents.length) {
                if (contents.subarray) {
                  contents = contents.subarray(position, position + length);
                } else {
                  contents = Array.prototype.slice.call(contents, position, position + length);
                }
              }
              HEAP8.set(contents, ptr);
            }
          }
          return { ptr, allocated };
        },
  msync(stream, buffer, offset, length, mmapFlags) {
          MEMFS.stream_ops.write(stream, buffer, 0, length, offset, false);
          // should we check if bytesWritten and length are the same?
          return 0;
        },
  },
  };
  
  var FS_modeStringToFlags = (str) => {
      if (typeof str != 'string') return str;
      var flagModes = {
        'r': 0,
        'r+': 2,
        'w': 512 | 64 | 1,
        'w+': 512 | 64 | 2,
        'a': 1024 | 64 | 1,
        'a+': 1024 | 64 | 2,
      };
      var flags = flagModes[str];
      if (typeof flags == 'undefined') {
        throw new Error(`Unknown file open mode: ${str}`);
      }
      return flags;
    };
  
  var FS_fileDataToTypedArray = (data) => {
      if (typeof data == 'string') {
        data = intArrayFromString(data, true);
      }
      if (!data.subarray) {
        data = new Uint8Array(data);
      }
      return data;
    };
  
  var FS_getMode = (canRead, canWrite) => {
      var mode = 0;
      if (canRead) mode |= 292 | 73;
      if (canWrite) mode |= 146;
      return mode;
    };
  
  
  var asyncLoad = async (url) => {
      var arrayBuffer = await readAsync(url);
      return new Uint8Array(arrayBuffer);
    };
  
  
  var FS_createDataFile = (...args) => FS.createDataFile(...args);
  
  var getUniqueRunDependency = (id) => {
      return id;
    };
  
  var dependenciesPromise = null;
  var resolveRunDependencies = async () => dependenciesPromise;
  var runDependencies = 0;
  
  
  var dependenciesPromiseResolve = null;
  var removeRunDependency = (id) => {
      runDependencies--;
  
      Module['monitorRunDependencies']?.(runDependencies);
  
      if (!runDependencies) {
        dependenciesPromiseResolve();
      }
    };
  
  
  var addRunDependency = (id) => {
      if (!runDependencies) {
        dependenciesPromise = new Promise((resolve) => dependenciesPromiseResolve = resolve);
      }
      runDependencies++;
  
      Module['monitorRunDependencies']?.(runDependencies);
  
    };
  
  
  var preloadPlugins = [];
  var FS_handledByPreloadPlugin = async (byteArray, fullname) => {
      // Ensure plugins are ready.
      if (typeof Browser != 'undefined') Browser.init();
  
      for (var plugin of preloadPlugins) {
        if (plugin['canHandle'](fullname)) {
          return plugin['handle'](byteArray, fullname);
        }
      }
      // If no plugin handled this file then return the original/unmodified
      // byteArray.
      return byteArray;
    };
  var FS_preloadFile = async (parent, name, url, canRead, canWrite, dontCreateFile, canOwn, preFinish) => {
      // TODO we should allow people to just pass in a complete filename instead
      // of parent and name being that we just join them anyways
      var fullname = name ? PATH_FS.resolve(PATH.join2(parent, name)) : parent;
      var dep = getUniqueRunDependency(`cp ${fullname}`); // might have several active requests for the same fullname
      addRunDependency(dep);
  
      try {
        var byteArray = url;
        if (typeof url == 'string') {
          byteArray = await asyncLoad(url);
        }
  
        byteArray = await FS_handledByPreloadPlugin(byteArray, fullname);
        preFinish?.();
        if (!dontCreateFile) {
          FS_createDataFile(parent, name, byteArray, canRead, canWrite, canOwn);
        }
      } finally {
        removeRunDependency(dep);
      }
    };
  var FS_createPreloadedFile = (parent, name, url, canRead, canWrite, onload, onerror, dontCreateFile, canOwn, preFinish) => {
      FS_preloadFile(parent, name, url, canRead, canWrite, dontCreateFile, canOwn, preFinish).then(onload).catch(onerror);
    };
  
  var FS = {
  root:null,
  mounts:[],
  devices:{
  },
  streams:[],
  nextInode:1,
  nameTable:null,
  currentPath:"/",
  initialized:false,
  ignorePermissions:true,
  filesystems:null,
  syncFSRequests:0,
  ErrnoError:class {
        name = 'ErrnoError';
        // We set the `name` property to be able to identify `FS.ErrnoError`
        // - the `name` is a standard ECMA-262 property of error objects. Kind of good to have it anyway.
        // - when using PROXYFS, an error can come from an underlying FS
        // as different FS objects have their own FS.ErrnoError each,
        // the test `err instanceof FS.ErrnoError` won't detect an error coming from another filesystem, causing bugs.
        // we'll use the reliable test `err.name == "ErrnoError"` instead
        constructor(errno) {
          this.errno = errno;
        }
      },
  FSStream:class {
        shared = {};
        get object() {
          return this.node;
        }
        set object(val) {
          this.node = val;
        }
        get isRead() {
          return (this.flags & 2097155) !== 1;
        }
        get isWrite() {
          return (this.flags & 2097155) !== 0;
        }
        get isAppend() {
          return (this.flags & 1024);
        }
        get flags() {
          return this.shared.flags;
        }
        set flags(val) {
          this.shared.flags = val;
        }
        get position() {
          return this.shared.position;
        }
        set position(val) {
          this.shared.position = val;
        }
      },
  FSNode:class {
        node_ops = {};
        stream_ops = {};
        readMode = 292 | 73;
        writeMode = 146;
        mounted = null;
        constructor(parent, name, mode, rdev) {
          if (!parent) {
            parent = this;  // root node sets parent to itself
          }
          this.parent = parent;
          this.mount = parent.mount;
          this.id = FS.nextInode++;
          this.name = name;
          this.mode = mode;
          this.rdev = rdev;
          this.atime = this.mtime = this.ctime = Date.now();
        }
        get read() {
          return (this.mode & this.readMode) === this.readMode;
        }
        set read(val) {
          val ? this.mode |= this.readMode : this.mode &= ~this.readMode;
        }
        get write() {
          return (this.mode & this.writeMode) === this.writeMode;
        }
        set write(val) {
          val ? this.mode |= this.writeMode : this.mode &= ~this.writeMode;
        }
        get isFolder() {
          return FS.isDir(this.mode);
        }
        get isDevice() {
          return FS.isChrdev(this.mode);
        }
        // The per-inode readiness wait-queue. The node carries a Set of listener
        // entries {cb}; producers (SOCKFS, PIPEFS) call notifyListeners on a
        // readiness transition, and poll()/epoll consume it. It lives on the node
        // (not the fd) so dup'd fds share one queue. Only nodes that derive real
        // readiness (sockets, pipes, and an epoll's own node) ever use this -
        // always-ready types (regular files, ttys) never register or notify.
        addListener(cb, exclusive = false) {
          var entry = {cb, exclusive};
          var listeners = (this.listeners ??= new Set());
          listeners.add(entry);
          return {listeners, entry};
        }
        notifyListeners(flags) {
          // Iterates the set without copying, which is safe ONLY under a
          // load-bearing contract that every internal listener must honour:
          //   1. A listener must not run user code synchronously (a poll waiter only
          //      resolves a Promise; an epoll registration only re-lists +
          //      re-notifies; the epoll callback only schedules a tick). User code
          //      runs on a later tick, never inside this loop.
          //   2. A listener may delete entries only from ITS OWN waiter, never from
          //      a sibling node's set that may be mid-iteration. (Deleting an entry
          //      of the set being iterated here is fine - a Set tolerates removal of
          //      a not-yet-visited entry mid-iteration; mutating a *different* node's
          //      set is fine because that set is not being iterated.)
          // Violating either gives silently skipped wakeups that are near-impossible
          // to reproduce. Any new producer/listener must preserve it.
          if (!this.listeners) return;
          // Fire every non-exclusive listener. Among EPOLLEXCLUSIVE registrations
          // (one fd watched by several epolls) wake only one, rotating round-robin
          // per node, to avoid a thundering herd. (Only epoll registrations are ever
          // exclusive; poll waiters and a node's own consumers are not.)
          var excl;
          for (var entry of this.listeners) {
            if (entry.exclusive) (excl ||= []).push(entry);
            else entry.cb(flags);
          }
          if (excl) {
            var i = (this.exclTurn || 0) % excl.length;
            this.exclTurn = i + 1;
            excl[i].cb(flags);
          }
        }
      },
  lookupPath(path, opts = {}) {
        if (!path) {
          throw new FS.ErrnoError(44);
        }
        opts.follow_mount ??= true
  
        if (!PATH.isAbs(path)) {
          path = FS.cwd() + '/' + path;
        }
  
        // limit max consecutive symlinks to SYMLOOP_MAX.
        linkloop: for (var nlinks = 0; nlinks < 40; nlinks++) {
          // split the absolute path
          var parts = path.split('/').filter((p) => !!p);
  
          // start at the root
          var current = FS.root;
          var current_path = '/';
  
          for (var i = 0; i < parts.length; i++) {
            var islast = (i === parts.length-1);
            if (islast && opts.parent) {
              // stop resolving
              break;
            }
  
            if (parts[i] === '.') {
              continue;
            }
  
            if (parts[i] === '..') {
              current_path = PATH.dirname(current_path);
              if (FS.isRoot(current)) {
                path = current_path + '/' + parts.slice(i + 1).join('/');
                // We're making progress here, don't let many consecutive ..'s
                // lead to ELOOP
                nlinks--;
                continue linkloop;
              } else {
                current = current.parent;
              }
              continue;
            }
  
            current_path = PATH.join2(current_path, parts[i]);
            try {
              current = FS.lookupNode(current, parts[i]);
            } catch (e) {
              // if noent_okay is true, suppress a ENOENT in the last component
              // and return an object with an undefined node. This is needed for
              // resolving symlinks in the path when creating a file.
              if ((e?.errno === 44) && islast && opts.noent_okay) {
                return { path: current_path };
              }
              throw e;
            }
  
            // jump to the mount's root node if this is a mountpoint
            if (FS.isMountpoint(current) && (!islast || opts.follow_mount)) {
              current = current.mounted.root;
            }
  
            // by default, lookupPath will not follow a symlink if it is the final path component.
            // setting opts.follow = true will override this behavior.
            if (FS.isLink(current.mode) && (!islast || opts.follow)) {
              if (!current.node_ops.readlink) {
                throw new FS.ErrnoError(52);
              }
              var link = current.node_ops.readlink(current);
              if (!PATH.isAbs(link)) {
                link = PATH.dirname(current_path) + '/' + link;
              }
              path = link + '/' + parts.slice(i + 1).join('/');
              continue linkloop;
            }
          }
          return { path: current_path, node: current };
        }
        throw new FS.ErrnoError(32);
      },
  getPath(node) {
        var path;
        while (true) {
          if (FS.isRoot(node)) {
            var mount = node.mount.mountpoint;
            if (!path) return mount;
            return mount[mount.length-1] !== '/' ? `${mount}/${path}` : mount + path;
          }
          path = path ? `${node.name}/${path}` : node.name;
          node = node.parent;
        }
      },
  hashName(parentid, name) {
        var hash = 0;
  
        for (var i = 0; i < name.length; i++) {
          hash = ((hash << 5) - hash + name.charCodeAt(i)) | 0;
        }
        return ((parentid + hash) >>> 0) % FS.nameTable.length;
      },
  hashAddNode(node) {
        var hash = FS.hashName(node.parent.id, node.name);
        node.name_next = FS.nameTable[hash];
        FS.nameTable[hash] = node;
      },
  hashRemoveNode(node) {
        var hash = FS.hashName(node.parent.id, node.name);
        if (FS.nameTable[hash] === node) {
          FS.nameTable[hash] = node.name_next;
        } else {
          var current = FS.nameTable[hash];
          while (current) {
            if (current.name_next === node) {
              current.name_next = node.name_next;
              break;
            }
            current = current.name_next;
          }
        }
      },
  lookupNode(parent, name) {
        var errCode = FS.mayLookup(parent);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        var hash = FS.hashName(parent.id, name);
        for (var node = FS.nameTable[hash]; node; node = node.name_next) {
          var nodeName = node.name;
          if (node.parent.id === parent.id && nodeName === name) {
            return node;
          }
        }
        // if we failed to find it in the cache, call into the VFS
        return FS.lookup(parent, name);
      },
  createNode(parent, name, mode, rdev) {
        var node = new FS.FSNode(parent, name, mode, rdev);
  
        FS.hashAddNode(node);
  
        return node;
      },
  destroyNode(node) {
        FS.hashRemoveNode(node);
      },
  isRoot(node) {
        return node === node.parent;
      },
  isMountpoint(node) {
        return !!node.mounted;
      },
  isFile(mode) {
        return (mode & 61440) === 32768;
      },
  isDir(mode) {
        return (mode & 61440) === 16384;
      },
  isLink(mode) {
        return (mode & 61440) === 40960;
      },
  isChrdev(mode) {
        return (mode & 61440) === 8192;
      },
  isBlkdev(mode) {
        return (mode & 61440) === 24576;
      },
  isFIFO(mode) {
        return (mode & 61440) === 4096;
      },
  isSocket(mode) {
        return (mode & 49152) === 49152;
      },
  flagsToPermissionString(flag) {
        var perms = ['r', 'w', 'rw'][flag & 3];
        if ((flag & 512)) {
          perms += 'w';
        }
        return perms;
      },
  nodePermissions(node, perms) {
        if (FS.ignorePermissions) {
          return 0;
        }
        // return 0 if any user, group or owner bits are set.
        if (perms.includes('r') && !(node.mode & 292)) {
          return 2;
        }
        if (perms.includes('w') && !(node.mode & 146)) {
          return 2;
        }
        if (perms.includes('x') && !(node.mode & 73)) {
          return 2;
        }
        return 0;
      },
  mayLookup(dir) {
        if (!FS.isDir(dir.mode)) return 54;
        var errCode = FS.nodePermissions(dir, 'x');
        if (errCode) return errCode;
        if (!dir.node_ops.lookup) return 2;
        return 0;
      },
  mayCreate(dir, name) {
        if (!FS.isDir(dir.mode)) {
          return 54;
        }
        try {
          var node = FS.lookupNode(dir, name);
          return 20;
        } catch (e) {
        }
        return FS.nodePermissions(dir, 'wx');
      },
  mayDelete(dir, name, isdir) {
        var node;
        try {
          node = FS.lookupNode(dir, name);
        } catch (e) {
          return e.errno;
        }
        var errCode = FS.nodePermissions(dir, 'wx');
        if (errCode) {
          return errCode;
        }
        if (isdir) {
          if (!FS.isDir(node.mode)) {
            return 54;
          }
          if (FS.isRoot(node) || FS.getPath(node) === FS.cwd()) {
            return 10;
          }
        } else if (FS.isDir(node.mode)) {
          return 31;
        }
        return 0;
      },
  mayOpen(node, flags) {
        if (!node) {
          return 44;
        }
        if (FS.isLink(node.mode)) {
          return 32;
        }
        var mode = FS.flagsToPermissionString(flags);
        if (FS.isDir(node.mode)) {
          // opening for write
          // TODO: check for O_SEARCH? (== search for dir only)
          if (mode !== 'r' || (flags & (512 | 64))) {
            return 31;
          }
        }
        return FS.nodePermissions(node, mode);
      },
  checkOpExists(op, err) {
        if (!op) {
          throw new FS.ErrnoError(err);
        }
        return op;
      },
  MAX_OPEN_FDS:4096,
  nextfd() {
        for (var fd = 0; fd <= FS.MAX_OPEN_FDS; fd++) {
          if (!FS.streams[fd]) {
            return fd;
          }
        }
        throw new FS.ErrnoError(33);
      },
  getStreamChecked(fd) {
        var stream = FS.getStream(fd);
        if (!stream) {
          throw new FS.ErrnoError(8);
        }
        return stream;
      },
  getStream:(fd) => FS.streams[fd],
  createStream(stream, fd = -1) {
  
        // clone it, so we can return an instance of FSStream
        stream = Object.assign(new FS.FSStream(), stream);
        if (fd == -1) {
          fd = FS.nextfd();
        }
        stream.fd = fd;
        FS.streams[fd] = stream;
        return stream;
      },
  closeStream(fd) {
        FS.streams[fd] = null;
      },
  dupStream(origStream, fd = -1) {
        var stream = FS.createStream(origStream, fd);
        stream.stream_ops?.dup?.(stream);
        return stream;
      },
  doSetAttr(stream, node, attr) {
        var setattr = stream?.stream_ops.setattr;
        var arg = setattr ? stream : node;
        setattr ??= node.node_ops.setattr;
        FS.checkOpExists(setattr, 63)
        try {
          setattr(arg, attr);
        } catch (e) {
          if (e instanceof RangeError) {
            throw new FS.ErrnoError(22);
          }
          throw e;
        }
      },
  chrdev_stream_ops:{
  open(stream) {
          var device = FS.getDevice(stream.node.rdev);
          // override node's stream ops with the device's
          stream.stream_ops = device.stream_ops;
          // forward the open call
          stream.stream_ops.open?.(stream);
        },
  llseek() {
          throw new FS.ErrnoError(70);
        },
  },
  major:(dev) => ((dev) >> 8),
  minor:(dev) => ((dev) & 0xff),
  makedev:(ma, mi) => ((ma) << 8 | (mi)),
  registerDevice(dev, ops) {
        FS.devices[dev] = { stream_ops: ops };
      },
  getDevice:(dev) => FS.devices[dev],
  getMounts(mount) {
        var mounts = [];
        var check = [mount];
  
        while (check.length) {
          var m = check.pop();
  
          mounts.push(m);
  
          check.push(...m.mounts);
        }
  
        return mounts;
      },
  syncfs(populate, callback) {
        if (typeof populate == 'function') {
          callback = populate;
          populate = false;
        }
  
        FS.syncFSRequests++;
  
        if (FS.syncFSRequests > 1) {
          err(`warning: ${FS.syncFSRequests} FS.syncfs operations in flight at once, probably just doing extra work`);
        }
  
        var mounts = FS.getMounts(FS.root.mount);
        var completed = 0;
  
        function doCallback(errCode) {
          FS.syncFSRequests--;
          return callback(errCode);
        }
  
        function done(errCode) {
          if (errCode) {
            if (!done.errored) {
              done.errored = true;
              return doCallback(errCode);
            }
            return;
          }
          if (++completed >= mounts.length) {
            doCallback(null);
          }
        };
  
        // sync all mounts
        for (var mount of mounts) {
          if (mount.type.syncfs) {
            mount.type.syncfs(mount, populate, done);
          } else {
            done(null);
          }
        }
      },
  mount(type, opts, mountpoint) {
        var root = mountpoint === '/';
        var pseudo = !mountpoint;
        var node;
  
        if (root && FS.root) {
          throw new FS.ErrnoError(10);
        } else if (!root && !pseudo) {
          var lookup = FS.lookupPath(mountpoint, { follow_mount: false });
  
          mountpoint = lookup.path;  // use the absolute path
          node = lookup.node;
  
          if (FS.isMountpoint(node)) {
            throw new FS.ErrnoError(10);
          }
  
          if (!FS.isDir(node.mode)) {
            throw new FS.ErrnoError(54);
          }
        }
  
        var mount = {
          type,
          opts,
          mountpoint,
          mounts: []
        };
  
        // create a root node for the fs
        var mountRoot = type.mount(mount);
        mountRoot.mount = mount;
        mount.root = mountRoot;
  
        if (root) {
          FS.root = mountRoot;
        } else if (node) {
          // set as a mountpoint
          node.mounted = mount;
  
          // add the new mount to the current mount's children
          if (node.mount) {
            node.mount.mounts.push(mount);
          }
        }
  
        return mountRoot;
      },
  unmount(mountpoint) {
        var lookup = FS.lookupPath(mountpoint, { follow_mount: false });
  
        if (!FS.isMountpoint(lookup.node)) {
          throw new FS.ErrnoError(28);
        }
  
        // destroy the nodes for this mount, and all its child mounts
        var node = lookup.node;
        var mount = node.mounted;
        var mounts = FS.getMounts(mount);
  
        for (var [hash, current] of Object.entries(FS.nameTable)) {
          while (current) {
            var next = current.name_next;
  
            if (mounts.includes(current.mount)) {
              FS.destroyNode(current);
            }
  
            current = next;
          }
        }
  
        // no longer a mountpoint
        node.mounted = null;
  
        // remove this mount from the child mounts
        var idx = node.mount.mounts.indexOf(mount);
        node.mount.mounts.splice(idx, 1);
      },
  lookup(parent, name) {
        return parent.node_ops.lookup(parent, name);
      },
  mknod(path, mode, dev) {
        var lookup = FS.lookupPath(path, { parent: true });
        var parent = lookup.node;
        var name = PATH.basename(path);
        if (!name) {
          throw new FS.ErrnoError(28);
        }
        if (name === '.' || name === '..') {
          throw new FS.ErrnoError(20);
        }
        var errCode = FS.mayCreate(parent, name);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        if (!parent.node_ops.mknod) {
          throw new FS.ErrnoError(63);
        }
        return parent.node_ops.mknod(parent, name, mode, dev);
      },
  statfs(path) {
        return FS.statfsNode(FS.lookupPath(path, {follow: true}).node);
      },
  statfsStream(stream) {
        // We keep a separate statfsStream function because noderawfs overrides
        // it. In noderawfs, stream.node is sometimes null. Instead, we need to
        // look at stream.path.
        return FS.statfsNode(stream.node);
      },
  statfsNode(node) {
        // NOTE: None of the defaults here are true. We're just returning safe and
        //       sane values. Currently nodefs and rawfs replace these defaults,
        //       other file systems leave them alone.
        var rtn = {
          bsize: 4096,
          frsize: 4096,
          blocks: 1e6,
          bfree: 5e5,
          bavail: 5e5,
          files: FS.nextInode,
          ffree: FS.nextInode - 1,
          fsid: 42,
          flags: 2,
          namelen: 255,
        };
  
        if (node.node_ops.statfs) {
          Object.assign(rtn, node.node_ops.statfs(node.mount.opts.root));
        }
        return rtn;
      },
  create(path, mode = 0o666) {
        mode &= 4095;
        mode |= 32768;
        return FS.mknod(path, mode, 0);
      },
  mkdir(path, mode = 0o777) {
        mode &= 511 | 512;
        mode |= 16384;
        return FS.mknod(path, mode, 0);
      },
  mkdirTree(path, mode) {
        var dirs = path.split('/');
        var d = '';
        for (var dir of dirs) {
          if (!dir) continue;
          if (d || PATH.isAbs(path)) d += '/';
          d += dir;
          try {
            FS.mkdir(d, mode);
          } catch(e) {
            if (e.errno != 20) throw e;
          }
        }
      },
  mkdev(path, mode, dev) {
        if (typeof dev == 'undefined') {
          dev = mode;
          mode = 0o666;
        }
        mode |= 8192;
        return FS.mknod(path, mode, dev);
      },
  symlink(oldpath, newpath) {
        if (!PATH_FS.resolve(oldpath)) {
          throw new FS.ErrnoError(44);
        }
        var lookup = FS.lookupPath(newpath, { parent: true });
        var parent = lookup.node;
        if (!parent) {
          throw new FS.ErrnoError(44);
        }
        var newname = PATH.basename(newpath);
        var errCode = FS.mayCreate(parent, newname);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        if (!parent.node_ops.symlink) {
          throw new FS.ErrnoError(63);
        }
        return parent.node_ops.symlink(parent, newname, oldpath);
      },
  link(oldpath, newpath, flags) {
        var lookup = FS.lookupPath(newpath, { parent: true });
        var parent = lookup.node;
        if (!parent) {
          throw new FS.ErrnoError(44);
        }
        var newname = PATH.basename(newpath);
        var errCode = FS.mayCreate(parent, newname);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        // Hardlinks are only supported by filesystem backends that provide a
        // `link` node op (e.g. NODERAWFS backed by the host). NODEFS omits it:
        // a host hardlink cannot be confined to the mount root.
        if (!parent.node_ops.link) {
          throw new FS.ErrnoError(34);
        }
        return parent.node_ops.link(parent, newname, oldpath, flags);
      },
  rename(old_path, new_path) {
        var old_dirname = PATH.dirname(old_path);
        var new_dirname = PATH.dirname(new_path);
        var old_name = PATH.basename(old_path);
        var new_name = PATH.basename(new_path);
        // parents must exist
        var lookup, old_dir, new_dir;
  
        // let the errors from non existent directories percolate up
        lookup = FS.lookupPath(old_path, { parent: true });
        old_dir = lookup.node;
        lookup = FS.lookupPath(new_path, { parent: true });
        new_dir = lookup.node;
  
        if (!old_dir || !new_dir) throw new FS.ErrnoError(44);
        // need to be part of the same mount
        if (old_dir.mount !== new_dir.mount) {
          throw new FS.ErrnoError(75);
        }
        // source must exist
        var old_node = FS.lookupNode(old_dir, old_name);
        // old path should not be an ancestor of the new path
        var relative = PATH_FS.relative(old_path, new_dirname);
        if (relative.charAt(0) !== '.') {
          throw new FS.ErrnoError(28);
        }
        // new path should not be an ancestor of the old path
        relative = PATH_FS.relative(new_path, old_dirname);
        if (relative.charAt(0) !== '.') {
          throw new FS.ErrnoError(55);
        }
        // see if the new path already exists
        var new_node;
        try {
          new_node = FS.lookupNode(new_dir, new_name);
        } catch (e) {
          // not fatal
        }
        // early out if nothing needs to change
        if (old_node === new_node) {
          return;
        }
        // we'll need to delete the old entry
        var isdir = FS.isDir(old_node.mode);
        var errCode = FS.mayDelete(old_dir, old_name, isdir);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        // need delete permissions if we'll be overwriting.
        // need create permissions if new doesn't already exist.
        errCode = new_node ?
          FS.mayDelete(new_dir, new_name, isdir) :
          FS.mayCreate(new_dir, new_name);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        if (!old_dir.node_ops.rename) {
          throw new FS.ErrnoError(63);
        }
        if (FS.isMountpoint(old_node) || (new_node && FS.isMountpoint(new_node))) {
          throw new FS.ErrnoError(10);
        }
        // if we are going to change the parent, check write permissions
        if (new_dir !== old_dir) {
          errCode = FS.nodePermissions(old_dir, 'w');
          if (errCode) {
            throw new FS.ErrnoError(errCode);
          }
        }
        // remove the node from the lookup hash
        FS.hashRemoveNode(old_node);
        // do the underlying fs rename
        try {
          old_dir.node_ops.rename(old_node, new_dir, new_name);
          // update old node (we do this here to avoid each backend
          // needing to)
          old_node.parent = new_dir;
        } catch (e) {
          throw e;
        } finally {
          // add the node back to the hash (in case node_ops.rename
          // changed its name)
          FS.hashAddNode(old_node);
        }
      },
  rmdir(path) {
        var lookup = FS.lookupPath(path, { parent: true });
        var parent = lookup.node;
        var name = PATH.basename(path);
        var node = FS.lookupNode(parent, name);
        var errCode = FS.mayDelete(parent, name, true);
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        if (!parent.node_ops.rmdir) {
          throw new FS.ErrnoError(63);
        }
        if (FS.isMountpoint(node)) {
          throw new FS.ErrnoError(10);
        }
        parent.node_ops.rmdir(parent, name);
        FS.destroyNode(node);
      },
  readdir(path) {
        var lookup = FS.lookupPath(path, { follow: true });
        var node = lookup.node;
        var readdir = FS.checkOpExists(node.node_ops.readdir, 54);
        return readdir(node);
      },
  unlink(path) {
        var lookup = FS.lookupPath(path, { parent: true });
        var parent = lookup.node;
        if (!parent) {
          throw new FS.ErrnoError(44);
        }
        var name = PATH.basename(path);
        var node = FS.lookupNode(parent, name);
        var errCode = FS.mayDelete(parent, name, false);
        if (errCode) {
          // According to POSIX, we should map EISDIR to EPERM, but
          // we instead do what Linux does (and we must, as we use
          // the musl linux libc).
          throw new FS.ErrnoError(errCode);
        }
        if (!parent.node_ops.unlink) {
          throw new FS.ErrnoError(63);
        }
        if (FS.isMountpoint(node)) {
          throw new FS.ErrnoError(10);
        }
        parent.node_ops.unlink(parent, name);
        FS.destroyNode(node);
      },
  readlink(path) {
        var lookup = FS.lookupPath(path);
        var link = lookup.node;
        if (!link) {
          throw new FS.ErrnoError(44);
        }
        if (!link.node_ops.readlink) {
          throw new FS.ErrnoError(28);
        }
        return link.node_ops.readlink(link);
      },
  stat(path, dontFollow) {
        var lookup = FS.lookupPath(path, { follow: !dontFollow });
        var node = lookup.node;
        var getattr = FS.checkOpExists(node.node_ops.getattr, 63);
        return getattr(node);
      },
  fstat(fd) {
        var stream = FS.getStreamChecked(fd);
        var node = stream.node;
        var getattr = stream.stream_ops.getattr;
        var arg = getattr ? stream : node;
        getattr ??= node.node_ops.getattr;
        FS.checkOpExists(getattr, 63)
        return getattr(arg);
      },
  lstat(path) {
        return FS.stat(path, true);
      },
  doChmod(stream, node, mode, dontFollow) {
        FS.doSetAttr(stream, node, {
          mode: (mode & 4095) | (node.mode & ~4095),
          ctime: Date.now(),
          dontFollow
        });
      },
  chmod(path, mode, dontFollow) {
        var node;
        if (typeof path == 'string') {
          var lookup = FS.lookupPath(path, { follow: !dontFollow });
          node = lookup.node;
        } else {
          node = path;
        }
        FS.doChmod(null, node, mode, dontFollow);
      },
  lchmod(path, mode) {
        FS.chmod(path, mode, true);
      },
  fchmod(fd, mode) {
        var stream = FS.getStreamChecked(fd);
        FS.doChmod(stream, stream.node, mode, false);
      },
  doChown(stream, node, dontFollow) {
        FS.doSetAttr(stream, node, {
          timestamp: Date.now(),
          dontFollow
          // we ignore the uid / gid for now
        });
      },
  chown(path, uid, gid, dontFollow) {
        var node;
        if (typeof path == 'string') {
          var lookup = FS.lookupPath(path, { follow: !dontFollow });
          node = lookup.node;
        } else {
          node = path;
        }
        FS.doChown(null, node, dontFollow);
      },
  lchown(path, uid, gid) {
        FS.chown(path, uid, gid, true);
      },
  fchown(fd, uid, gid) {
        var stream = FS.getStreamChecked(fd);
        FS.doChown(stream, stream.node, false);
      },
  doTruncate(stream, node, len) {
        if (FS.isDir(node.mode)) {
          throw new FS.ErrnoError(31);
        }
        if (!FS.isFile(node.mode)) {
          throw new FS.ErrnoError(28);
        }
        var errCode = FS.nodePermissions(node, 'w');
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        FS.doSetAttr(stream, node, {
          size: len,
          timestamp: Date.now()
        });
      },
  truncate(path, len) {
        if (len < 0) {
          throw new FS.ErrnoError(28);
        }
        var node;
        if (typeof path == 'string') {
          var lookup = FS.lookupPath(path, { follow: true });
          node = lookup.node;
        } else {
          node = path;
        }
        FS.doTruncate(null, node, len);
      },
  ftruncate(fd, len) {
        var stream = FS.getStreamChecked(fd);
        if (len < 0 || (stream.flags & 2097155) === 0) {
          throw new FS.ErrnoError(28);
        }
        FS.doTruncate(stream, stream.node, len);
      },
  utime(path, atime, mtime, dontFollow) {
        var lookup = FS.lookupPath(path, { follow: !dontFollow });
        FS.doSetAttr(null, lookup.node, {
          atime: atime,
          mtime: mtime,
          dontFollow
        });
      },
  open(path, flags, mode = 0o666) {
        if (path === '') {
          throw new FS.ErrnoError(44);
        }
        flags = FS_modeStringToFlags(flags);
        if ((flags & 64)) {
          mode = (mode & 4095) | 32768;
        } else {
          mode = 0;
        }
        var node;
        var isDirPath;
        if (typeof path == 'object') {
          node = path;
        } else {
          isDirPath = path.endsWith('/');
          // noent_okay makes it so that if the final component of the path
          // doesn't exist, lookupPath returns `node: undefined`. `path` will be
          // updated to point to the target of all symlinks.
          var lookup = FS.lookupPath(path, {
            follow: !(flags & 131072),
            noent_okay: true
          });
          node = lookup.node;
          path = lookup.path;
        }
        // perhaps we need to create the node
        var created = false;
        if ((flags & 64)) {
          if (node) {
            // if O_CREAT and O_EXCL are set, error out if the node already exists
            if ((flags & 128)) {
              throw new FS.ErrnoError(20);
            }
          } else if (isDirPath) {
            throw new FS.ErrnoError(31);
          } else {
            // node doesn't exist, try to create it
            // Ignore the permission bits here to ensure we can `open` this new
            // file below. We use chmod below to apply the permissions once the
            // file is open.
            node = FS.mknod(path, mode | 0o777, 0);
            created = true;
          }
        }
        if (!node) {
          throw new FS.ErrnoError(44);
        }
        // can't truncate a device
        if (FS.isChrdev(node.mode)) {
          flags &= ~512;
        }
        // if asked only for a directory, then this must be one
        if ((flags & 65536) && !FS.isDir(node.mode)) {
          throw new FS.ErrnoError(54);
        }
        // check permissions, if this is not a file we just created now (it is ok to
        // create and write to a file with read-only permissions; it is read-only
        // for later use)
        if (!created) {
          var errCode = FS.mayOpen(node, flags);
          if (errCode) {
            throw new FS.ErrnoError(errCode);
          }
        }
        // do truncation if necessary
        if ((flags & 512) && !created) {
          FS.truncate(node, 0);
        }
        // we've already handled these, don't pass down to the underlying vfs
        flags &= ~(128 | 512 | 131072);
  
        // register the stream with the filesystem
        var stream = FS.createStream({
          node,
          path: FS.getPath(node),  // we want the absolute path to the node
          flags,
          seekable: true,
          position: 0,
          stream_ops: node.stream_ops,
          // used by the file family libc calls (fopen, fwrite, ferror, etc.)
          ungotten: [],
          error: false
        });
        // call the new stream's open function
        if (stream.stream_ops.open) {
          stream.stream_ops.open(stream);
        }
        if (created) {
          FS.chmod(node, mode & 0o777);
        }
        return stream;
      },
  close(stream) {
        if (FS.isClosed(stream)) {
          throw new FS.ErrnoError(8);
        }
        if (stream.getdents) stream.getdents = null; // free readdir state
        // The fd is going away: wake anything waiting on it (poll/epoll) with
        // POLLNVAL so a blocking wait unblocks and an epoll registration is evicted
        // on its next derive. Only sockets/pipes/epoll ever carry a wait-queue, so
        // for every other stream (incl. nodeless noderawfs stdio) this is a no-op.
        stream.node?.notifyListeners(32);
        try {
          if (stream.stream_ops.close) {
            stream.stream_ops.close(stream);
          }
        } catch (e) {
          throw e;
        } finally {
          FS.closeStream(stream.fd);
        }
        stream.fd = null;
      },
  isClosed(stream) {
        return stream.fd === null;
      },
  llseek(stream, offset, whence) {
        if (FS.isClosed(stream)) {
          throw new FS.ErrnoError(8);
        }
        if (!stream.seekable || !stream.stream_ops.llseek) {
          throw new FS.ErrnoError(70);
        }
        if (whence != 0 && whence != 1 && whence != 2) {
          throw new FS.ErrnoError(28);
        }
        stream.position = stream.stream_ops.llseek(stream, offset, whence);
        stream.ungotten = [];
        return stream.position;
      },
  read(stream, buffer, offset, length, position) {
        if (length < 0 || position < 0) {
          throw new FS.ErrnoError(28);
        }
        if (FS.isClosed(stream)) {
          throw new FS.ErrnoError(8);
        }
        if ((stream.flags & 2097155) === 1) {
          throw new FS.ErrnoError(8);
        }
        if (FS.isDir(stream.node.mode)) {
          throw new FS.ErrnoError(31);
        }
        if (!stream.stream_ops.read) {
          throw new FS.ErrnoError(28);
        }
        var seeking = typeof position != 'undefined';
        if (!seeking) {
          position = stream.position;
        } else if (!stream.seekable) {
          throw new FS.ErrnoError(70);
        }
        var bytesRead = stream.stream_ops.read(stream, buffer, offset, length, position);
        if (!seeking) stream.position += bytesRead;
        return bytesRead;
      },
  write(stream, buffer, offset, length, position, canOwn) {
        if (length < 0 || position < 0) {
          throw new FS.ErrnoError(28);
        }
        if (FS.isClosed(stream)) {
          throw new FS.ErrnoError(8);
        }
        if ((stream.flags & 2097155) === 0) {
          throw new FS.ErrnoError(8);
        }
        if (FS.isDir(stream.node.mode)) {
          throw new FS.ErrnoError(31);
        }
        if (!stream.stream_ops.write) {
          throw new FS.ErrnoError(28);
        }
        if (stream.seekable && stream.flags & 1024) {
          // seek to the end before writing in append mode
          FS.llseek(stream, 0, 2);
        }
        var seeking = typeof position != 'undefined';
        if (!seeking) {
          position = stream.position;
        } else if (!stream.seekable) {
          throw new FS.ErrnoError(70);
        }
        var bytesWritten = stream.stream_ops.write(stream, buffer, offset, length, position, canOwn);
        if (!seeking) stream.position += bytesWritten;
        return bytesWritten;
      },
  mmap(stream, length, position, prot, flags) {
        // User requests writing to file (prot & PROT_WRITE != 0).
        // Checking if we have permissions to write to the file unless
        // MAP_PRIVATE flag is set. According to POSIX spec it is possible
        // to write to file opened in read-only mode with MAP_PRIVATE flag,
        // as all modifications will be visible only in the memory of
        // the current process.
        if ((prot & 2)
            && !(flags & 2)
            && (stream.flags & 2097155) !== 2) {
          throw new FS.ErrnoError(2);
        }
        if ((stream.flags & 2097155) === 1) {
          throw new FS.ErrnoError(2);
        }
        if (!stream.stream_ops.mmap) {
          throw new FS.ErrnoError(43);
        }
        if (!length) {
          throw new FS.ErrnoError(28);
        }
        return stream.stream_ops.mmap(stream, length, position, prot, flags);
      },
  msync(stream, buffer, offset, length, mmapFlags) {
        if (!stream.stream_ops.msync) {
          return 0;
        }
        return stream.stream_ops.msync(stream, buffer, offset, length, mmapFlags);
      },
  ioctl(stream, cmd, arg) {
        if (!stream.stream_ops.ioctl) {
          throw new FS.ErrnoError(59);
        }
        return stream.stream_ops.ioctl(stream, cmd, arg);
      },
  readFile(path, opts = {}) {
        opts.flags = opts.flags ?? 0;
        opts.encoding = opts.encoding ?? 'binary';
        if (opts.encoding !== 'utf8' && opts.encoding !== 'binary') {
          abort(`Invalid encoding type "${opts.encoding}"`);
        }
        var stream = FS.open(path, opts.flags);
        var stat = FS.stat(path);
        var length = stat.size;
        var buf = new Uint8Array(length);
        FS.read(stream, buf, 0, length, 0);
        if (opts.encoding === 'utf8') {
          buf = UTF8ArrayToString(buf);
        }
        FS.close(stream);
        return buf;
      },
  writeFile(path, data, opts = {}) {
        opts.flags = opts.flags ?? 577;
        var stream = FS.open(path, opts.flags, opts.mode);
        data = FS_fileDataToTypedArray(data);
        FS.write(stream, data, 0, data.byteLength, undefined, opts.canOwn);
        FS.close(stream);
      },
  cwd:() => FS.currentPath,
  chdir(path) {
        var lookup = FS.lookupPath(path, { follow: true });
        if (lookup.node === null) {
          throw new FS.ErrnoError(44);
        }
        if (!FS.isDir(lookup.node.mode)) {
          throw new FS.ErrnoError(54);
        }
        var errCode = FS.nodePermissions(lookup.node, 'x');
        if (errCode) {
          throw new FS.ErrnoError(errCode);
        }
        FS.currentPath = lookup.path;
      },
  createDefaultDirectories() {
        FS.mkdir('/tmp');
        FS.mkdir('/home');
        FS.mkdir('/home/web_user');
      },
  createDefaultDevices() {
        // create /dev
        FS.mkdir('/dev');
        // setup /dev/null
        FS.registerDevice(FS.makedev(1, 3), {
          read: () => 0,
          write: (stream, buffer, offset, length, pos) => length,
          llseek: () => 0,
        });
        FS.mkdev('/dev/null', FS.makedev(1, 3));
        // setup /dev/tty and /dev/tty1
        // stderr needs to print output using err() rather than out()
        // so we register a second tty just for it.
        TTY.register(FS.makedev(5, 0), TTY.default_tty_ops);
        TTY.register(FS.makedev(6, 0), TTY.default_tty1_ops);
        FS.mkdev('/dev/tty', FS.makedev(5, 0));
        FS.mkdev('/dev/tty1', FS.makedev(6, 0));
        // setup /dev/[u]random
        // use a buffer to avoid overhead of individual crypto calls per byte
        var randomBuffer = new Uint8Array(1024), randomLeft = 0;
        var randomByte = () => {
          if (!randomLeft) {
            randomFill(randomBuffer);
            randomLeft = randomBuffer.byteLength;
          }
          return randomBuffer[--randomLeft];
        };
        FS.createDevice('/dev', 'random', randomByte);
        FS.createDevice('/dev', 'urandom', randomByte);
        // we're not going to emulate the actual shm device,
        // just create the tmp dirs that reside in it commonly
        FS.mkdir('/dev/shm');
        FS.mkdir('/dev/shm/tmp');
      },
  createSpecialDirectories() {
        // create /proc/self/fd which allows /proc/self/fd/6 => readlink gives the
        // name of the stream for fd 6 (see test_unistd_ttyname)
        FS.mkdir('/proc');
        var proc_self = FS.mkdir('/proc/self');
        FS.mkdir('/proc/self/fd');
        FS.mount({
          mount() {
            var node = FS.createNode(proc_self, 'fd', 16895, 73);
            node.stream_ops = {
              llseek: MEMFS.stream_ops.llseek,
            };
            node.node_ops = {
              lookup(parent, name) {
                var fd = +name;
                var stream = FS.getStreamChecked(fd);
                var ret = {
                  parent: null,
                  mount: { mountpoint: 'fake' },
                  node_ops: { readlink: () => stream.path },
                  id: fd + 1,
                };
                ret.parent = ret; // make it look like a simple root node
                return ret;
              },
              readdir() {
                return Array.from(FS.streams.entries())
                  .filter(([k, v]) => v)
                  .map(([k, v]) => k.toString());
              }
            };
            return node;
          }
        }, {}, '/proc/self/fd');
      },
  createStandardStreams(input, output, error) {
        // TODO deprecate the old functionality of a single
        // input / output callback and that utilizes FS.createDevice
        // and instead require a unique set of stream ops
  
        // by default, we symlink the standard streams to the
        // default tty devices. however, if the standard streams
        // have been overwritten we create a unique device for
        // them instead.
        if (input) {
          FS.createDevice('/dev', 'stdin', input);
        } else {
          FS.symlink('/dev/tty', '/dev/stdin');
        }
        if (output) {
          FS.createDevice('/dev', 'stdout', null, output);
        } else {
          FS.symlink('/dev/tty', '/dev/stdout');
        }
        if (error) {
          FS.createDevice('/dev', 'stderr', null, error);
        } else {
          FS.symlink('/dev/tty1', '/dev/stderr');
        }
  
        // open default streams for the stdin, stdout and stderr devices
        var stdin = FS.open('/dev/stdin', 0);
        var stdout = FS.open('/dev/stdout', 1);
        var stderr = FS.open('/dev/stderr', 1);
      },
  staticInit() {
        FS.nameTable = new Array(4096);
  
        FS.mount(MEMFS, {}, '/');
  
        FS.createDefaultDirectories();
        FS.createDefaultDevices();
        FS.createSpecialDirectories();
  
        FS.filesystems = {
          'MEMFS': MEMFS,
        };
      },
  init(input, output, error) {
        FS.initialized = true;
  
        // Allow Module.stdin etc. to provide defaults, if none explicitly passed to us here
        input ??= Module['stdin'];
        output ??= Module['stdout'];
        error ??= Module['stderr'];
  
        FS.createStandardStreams(input, output, error);
      },
  quit() {
        FS.initialized = false;
        // force-flush all streams, so we get musl std streams printed out
        // close all of our streams
        for (var stream of FS.streams) {
          if (stream) {
            FS.close(stream);
          }
        }
      },
  findObject(path, dontResolveLastLink) {
        var ret = FS.analyzePath(path, dontResolveLastLink);
        if (!ret.exists) {
          return null;
        }
        return ret.object;
      },
  analyzePath(path, dontResolveLastLink) {
        // operate from within the context of the symlink's target
        try {
          var lookup = FS.lookupPath(path, { follow: !dontResolveLastLink });
          path = lookup.path;
        } catch (e) {
        }
        var ret = {
          isRoot: false, exists: false, error: 0, name: null, path: null, object: null,
          parentExists: false, parentPath: null, parentObject: null
        };
        try {
          var lookup = FS.lookupPath(path, { parent: true });
          ret.parentExists = true;
          ret.parentPath = lookup.path;
          ret.parentObject = lookup.node;
          ret.name = PATH.basename(path);
          lookup = FS.lookupPath(path, { follow: !dontResolveLastLink });
          ret.exists = true;
          ret.path = lookup.path;
          ret.object = lookup.node;
          ret.name = lookup.node.name;
          ret.isRoot = lookup.path === '/';
        } catch (e) {
          ret.error = e.errno;
        };
        return ret;
      },
  createPath(parent, path, canRead, canWrite) {
        parent = typeof parent == 'string' ? parent : FS.getPath(parent);
        var parts = path.split('/').reverse();
        while (parts.length) {
          var part = parts.pop();
          if (!part) continue;
          var current = PATH.join2(parent, part);
          try {
            FS.mkdir(current);
          } catch (e) {
            if (e.errno != 20) throw e;
          }
          parent = current;
        }
        return current;
      },
  createFile(parent, name, properties, canRead, canWrite) {
        var path = PATH.join2(typeof parent == 'string' ? parent : FS.getPath(parent), name);
        var mode = FS_getMode(canRead, canWrite);
        return FS.create(path, mode);
      },
  createDataFile(parent, name, data, canRead, canWrite, canOwn) {
        var path = name;
        if (parent) {
          parent = typeof parent == 'string' ? parent : FS.getPath(parent);
          path = name ? PATH.join2(parent, name) : parent;
        }
        var mode = FS_getMode(canRead, canWrite);
        var node = FS.create(path, mode);
        if (data) {
          data = FS_fileDataToTypedArray(data);
          // make sure we can write to the file
          FS.chmod(node, mode | 146);
          var stream = FS.open(node, 577);
          FS.write(stream, data, 0, data.length, 0, canOwn);
          FS.close(stream);
          FS.chmod(node, mode);
        }
      },
  createDevice(parent, name, input, output) {
        var path = PATH.join2(typeof parent == 'string' ? parent : FS.getPath(parent), name);
        var mode = FS_getMode(!!input, !!output);
        FS.createDevice.major ??= 64;
        var dev = FS.makedev(FS.createDevice.major++, 0);
        // Create a fake device that a set of stream ops to emulate
        // the old behavior.
        FS.registerDevice(dev, {
          open(stream) {
            stream.seekable = false;
          },
          close(stream) {
            // flush any pending line data
            if (output?.buffer?.length) {
              output(10);
            }
          },
          read(stream, buffer, offset, length, pos /* ignored */) {
            var bytesRead = 0;
            for (var i = 0; i < length; i++) {
              var result;
              try {
                result = input();
              } catch (e) {
                throw new FS.ErrnoError(29);
              }
              if (result === undefined && !bytesRead) {
                throw new FS.ErrnoError(6);
              }
              if (result === null || result === undefined) break;
              bytesRead++;
              buffer[offset+i] = result;
            }
            if (bytesRead) {
              stream.node.atime = Date.now();
            }
            return bytesRead;
          },
          write(stream, buffer, offset, length, pos) {
            for (var i = 0; i < length; i++) {
              try {
                output(buffer[offset+i]);
              } catch (e) {
                throw new FS.ErrnoError(29);
              }
            }
            if (length) {
              stream.node.mtime = stream.node.ctime = Date.now();
            }
            return i;
          }
        });
        return FS.mkdev(path, mode, dev);
      },
  forceLoadFile(obj) {
        if (obj.isDevice || obj.isFolder || obj.link || obj.contents) return true;
        if (globalThis.XMLHttpRequest) {
          abort('Lazy loading should have been performed (contents set) in createLazyFile, but it was not. Lazy loading only works in web workers. Use --embed-file or --preload-file in emcc on the main thread.');
        } else { // Command-line.
          try {
            obj.contents = readBinary(obj.url);
          } catch (e) {
            throw new FS.ErrnoError(29);
          }
        }
      },
  createLazyFile(parent, name, url, canRead, canWrite) {
        // Lazy chunked Uint8Array (implements get and length from Uint8Array).
        // Actual getting is abstracted away for eventual reuse.
        class LazyUint8Array {
          lengthKnown = false;
          chunks = []; // Loaded chunks. Index is the chunk number
          get(idx) {
            if (idx > this.length-1 || idx < 0) {
              return undefined;
            }
            var chunkOffset = idx % this.chunkSize;
            var chunkNum = (idx / this.chunkSize)|0;
            return this.getter(chunkNum)[chunkOffset];
          }
          setDataGetter(getter) {
            this.getter = getter;
          }
          cacheLength() {
            // Find length
            var xhr = new XMLHttpRequest();
            xhr.open('HEAD', url, false);
            xhr.send(null);
            if (!(xhr.status >= 200 && xhr.status < 300 || xhr.status === 304)) abort(`Couldn't load ${url}. Status: ${xhr.status}`);
            var datalength = Number(xhr.getResponseHeader('Content-length'));
            var header;
            var hasByteServing = (header = xhr.getResponseHeader('Accept-Ranges')) && header === 'bytes';
            var usesGzip = (header = xhr.getResponseHeader('Content-Encoding')) && header === 'gzip';
  
            var chunkSize = 1024*1024; // Chunk size in bytes
  
            if (!hasByteServing) chunkSize = datalength;
  
            // Function to get a range from the remote URL.
            var doXHR = (from, to) => {
              if (from > to) abort(`invalid range (${from}, ${to}) or no bytes requested!`);
              if (to > datalength-1) abort(`only ${datalength} bytes available! programmer error!`);
  
              // TODO: Use mozResponseArrayBuffer, responseStream, etc. if available.
              var xhr = new XMLHttpRequest();
              xhr.open('GET', url, false);
              if (datalength !== chunkSize) xhr.setRequestHeader('Range', `bytes=${from}-${to}`);
  
              // Some hints to the browser that we want binary data.
              xhr.responseType = 'arraybuffer';
              if (xhr.overrideMimeType) {
                xhr.overrideMimeType('text/plain; charset=x-user-defined');
              }
  
              xhr.send(null);
              if (!(xhr.status >= 200 && xhr.status < 300 || xhr.status === 304)) abort(`Couldn't load ${url}. Status: ${xhr.status}`);
              if (xhr.response !== undefined) {
                return new Uint8Array(/** @type{Array<number>} */(xhr.response || []));
              }
              return intArrayFromString(xhr.responseText ?? '', true);
            };
            var lazyArray = this;
            lazyArray.setDataGetter((chunkNum) => {
              var start = chunkNum * chunkSize;
              var end = (chunkNum+1) * chunkSize - 1; // including this byte
              end = Math.min(end, datalength-1); // if datalength-1 is selected, this is the last block
              if (typeof lazyArray.chunks[chunkNum] == 'undefined') {
                lazyArray.chunks[chunkNum] = doXHR(start, end);
              }
              if (typeof lazyArray.chunks[chunkNum] == 'undefined') abort('doXHR failed!');
              return lazyArray.chunks[chunkNum];
            });
  
            if (usesGzip || !datalength) {
              // if the server uses gzip or doesn't supply the length, we have to download the whole file to get the (uncompressed) length
              chunkSize = datalength = 1; // this will force getter(0)/doXHR do download the whole file
              datalength = this.getter(0).length;
              chunkSize = datalength;
              out('LazyFiles on gzip forces download of the whole file when length is accessed');
            }
  
            this._length = datalength;
            this._chunkSize = chunkSize;
            this.lengthKnown = true;
          }
          get length() {
            if (!this.lengthKnown) {
              this.cacheLength();
            }
            return this._length;
          }
          get chunkSize() {
            if (!this.lengthKnown) {
              this.cacheLength();
            }
            return this._chunkSize;
          }
        }
  
        if (globalThis.XMLHttpRequest) {
          if (!ENVIRONMENT_IS_WORKER) abort('Cannot do synchronous binary XHRs outside webworkers in modern browsers. Use --embed-file or --preload-file in emcc');
          var lazyArray = new LazyUint8Array();
          var properties = { isDevice: false, contents: lazyArray };
        } else {
          var properties = { isDevice: false, url: url };
        }
  
        var node = FS.createFile(parent, name, properties, canRead, canWrite);
        // This is a total hack, but I want to get this lazy file code out of the
        // core of MEMFS. If we want to keep this lazy file concept I feel it should
        // be its own thin LAZYFS proxying calls to MEMFS.
        if (properties.contents) {
          node.contents = properties.contents;
        } else if (properties.url) {
          node.contents = null;
          node.url = properties.url;
        }
        // Add a function that defers querying the file size until it is asked the first time.
        Object.defineProperties(node, {
          usedBytes: {
            get: function() { return this.contents.length; }
          }
        });
        // override each stream op with one that tries to force load the lazy file first
        var stream_ops = {};
        for (const [key, fn] of Object.entries(node.stream_ops)) {
          stream_ops[key] = (...args) => {
            FS.forceLoadFile(node);
            return fn(...args);
          };
        }
        function writeChunks(stream, buffer, offset, length, position) {
          var contents = stream.node.contents;
          if (position >= contents.length)
            return 0;
          var size = Math.min(contents.length - position, length);
          if (contents.slice) { // normal array
            for (var i = 0; i < size; i++) {
              buffer[offset + i] = contents[position + i];
            }
          } else {
            for (var i = 0; i < size; i++) { // LazyUint8Array from sync binary XHR
              buffer[offset + i] = contents.get(position + i);
            }
          }
          return size;
        }
        // use a custom read function
        stream_ops.read = (stream, buffer, offset, length, position) => {
          FS.forceLoadFile(node);
          return writeChunks(stream, buffer, offset, length, position)
        };
        // use a custom mmap function
        stream_ops.mmap = (stream, length, position, prot, flags) => {
          FS.forceLoadFile(node);
          var ptr = mmapAlloc(length);
          if (!ptr) {
            throw new FS.ErrnoError(48);
          }
          writeChunks(stream, HEAP8, ptr, length, position);
          return { ptr, allocated: true };
        };
        node.stream_ops = stream_ops;
        return node;
      },
  };
  
  
  /** @type {!Uint8Array} */
  var HEAPU8;
  
    /**
   * Given a pointer 'ptr' to a null-terminated UTF8-encoded string in the
   * emscripten HEAP, returns a copy of that string as a Javascript String object.
   *
   * @param {number} ptr
   * @param {number=} maxBytesToRead - An optional length that specifies the
   *   maximum number of bytes to read. You can omit this parameter to scan the
   *   string until the first 0 byte. If maxBytesToRead is passed, and the string
   *   at [ptr, ptr+maxBytesToReadr[ contains a null byte in the middle, then the
   *   string will cut short at that byte index.
   * @param {boolean=} ignoreNul - If true, the function will not stop on a NUL character.
   * @return {string}
   */
  var UTF8ToString = (ptr, maxBytesToRead, ignoreNul) => {
      return ptr ? UTF8ArrayToString(HEAPU8, ptr, maxBytesToRead, ignoreNul) : '';
    };
  
  
  
  /** @type {!Uint32Array} */
  var HEAPU32;
  
  /** not-@type {!BigInt64Array} */
  var HEAP64;
  var SYSCALLS = {
  currentUmask:18,
  calculateAt(dirfd, path, allowEmpty) {
        if (PATH.isAbs(path)) {
          return path;
        }
        // relative path
        var dir;
        if (dirfd === -100) {
          dir = FS.cwd();
        } else {
          var dirstream = SYSCALLS.getStreamFromFD(dirfd);
          dir = dirstream.path;
        }
        if (path.length == 0) {
          if (!allowEmpty) {
            throw new FS.ErrnoError(44);;
          }
          return dir;
        }
        return dir + '/' + path;
      },
  writeStat(buf, stat) {
        HEAPU32[((buf)>>2)] = stat.dev;
        HEAPU32[(((buf)+(4))>>2)] = stat.mode;
        HEAPU32[(((buf)+(8))>>2)] = stat.nlink;
        HEAPU32[(((buf)+(12))>>2)] = stat.uid;
        HEAPU32[(((buf)+(16))>>2)] = stat.gid;
        HEAPU32[(((buf)+(20))>>2)] = stat.rdev;
        HEAP64[(((buf)+(24))>>3)] = BigInt(stat.size);
        HEAP32[(((buf)+(32))>>2)] = 4096;
        HEAP32[(((buf)+(36))>>2)] = stat.blocks;
        var atime = stat.atime.getTime();
        var mtime = stat.mtime.getTime();
        var ctime = stat.ctime.getTime();
        HEAP64[(((buf)+(40))>>3)] = BigInt(Math.floor(atime / 1000));
        HEAPU32[(((buf)+(48))>>2)] = (atime % 1000) * 1000 * 1000;
        HEAP64[(((buf)+(56))>>3)] = BigInt(Math.floor(mtime / 1000));
        HEAPU32[(((buf)+(64))>>2)] = (mtime % 1000) * 1000 * 1000;
        HEAP64[(((buf)+(72))>>3)] = BigInt(Math.floor(ctime / 1000));
        HEAPU32[(((buf)+(80))>>2)] = (ctime % 1000) * 1000 * 1000;
        HEAP64[(((buf)+(88))>>3)] = BigInt(stat.ino);
        return 0;
      },
  writeStatFs(buf, stats) {
        HEAPU32[(((buf)+(4))>>2)] = stats.bsize;
        HEAPU32[(((buf)+(60))>>2)] = stats.bsize;
        HEAP64[(((buf)+(8))>>3)] = BigInt(stats.blocks);
        HEAP64[(((buf)+(16))>>3)] = BigInt(stats.bfree);
        HEAP64[(((buf)+(24))>>3)] = BigInt(stats.bavail);
        HEAP64[(((buf)+(32))>>3)] = BigInt(stats.files);
        HEAP64[(((buf)+(40))>>3)] = BigInt(stats.ffree);
        HEAPU32[(((buf)+(48))>>2)] = stats.fsid;
        HEAPU32[(((buf)+(64))>>2)] = stats.flags;  // ST_NOSUID
        HEAPU32[(((buf)+(56))>>2)] = stats.namelen;
      },
  doMsync(addr, stream, len, flags, offset) {
        if (!FS.isFile(stream.node.mode)) {
          throw new FS.ErrnoError(43);
        }
        if (flags & 2) {
          // MAP_PRIVATE calls need not to be synced back to underlying fs
          return 0;
        }
        var buffer = HEAPU8.subarray(addr, addr + len);
        FS.msync(stream, buffer, offset, len, flags);
      },
  getStreamFromFD(fd) {
        var stream = FS.getStreamChecked(fd);
        return stream;
      },
  varargs:undefined,
  getStr(ptr) {
        var ret = UTF8ToString(ptr);
        return ret;
      },
  };
  
  /** @type {!Int16Array} */
  var HEAP16;
  function ___syscall_fcntl64(fd, cmd, varargs) {
  SYSCALLS.varargs = varargs;
  try {
  
      var stream = SYSCALLS.getStreamFromFD(fd);
      switch (cmd) {
        case 0: {
          var arg = syscallGetVarargI();
          if (arg < 0) {
            return -28;
          }
          while (FS.streams[arg]) {
            arg++;
          }
          var newStream;
          newStream = FS.dupStream(stream, arg);
          return newStream.fd;
        }
        case 1:
        case 2:
          return 0;  // FD_CLOEXEC makes no sense for a single process.
        case 3:
          return stream.flags;
        case 4: {
          var arg = syscallGetVarargI();
          var mask = 289792;
          stream.flags = (stream.flags & ~mask) | (arg & mask);
          return 0;
        }
        case 12: {
          var arg = syscallGetVarargP();
          var offset = 0;
          // We're always unlocked.
          HEAP16[(((arg)+(offset))>>1)] = 2;
          return 0;
        }
        case 13:
        case 14:
          // Pretend that the locking is successful. These are process-level locks,
          // and Emscripten programs are a single process. If we supported linking a
          // filesystem between programs, we'd need to do more here.
          // See https://github.com/emscripten-core/emscripten/issues/23697
          return 0;
      }
      return -28;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  function ___syscall_fstat64(fd, buf) {
  try {
  
      return SYSCALLS.writeStat(buf, FS.fstat(fd));
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  
  var stringToUTF8 = (str, outPtr, maxBytesToWrite) => {
      return stringToUTF8Array(str, HEAPU8, outPtr, maxBytesToWrite);
    };
  
  
  
  
  function ___syscall_getdents64(fd, dirp, count) {
  try {
  
      var stream = SYSCALLS.getStreamFromFD(fd)
      stream.getdents ||= FS.readdir(stream.path);
  
      var struct_size = 280;
      var pos = 0;
      var off = FS.llseek(stream, 0, 1);
  
      var startIdx = Math.floor(off / struct_size);
      var endIdx = Math.min(stream.getdents.length, startIdx + Math.floor(count/struct_size))
      for (var idx = startIdx; idx < endIdx; idx++) {
        var id;
        var type;
        var name = stream.getdents[idx];
        if (name === '.') {
          id = stream.node.id;
          type = 4;
        }
        else if (name === '..') {
          var lookup = FS.lookupPath(stream.path, { parent: true });
          id = lookup.node.id;
          type = 4;
        }
        else {
          var child;
          try {
            child = FS.lookupNode(stream.node, name);
          } catch (e) {
            // If the entry is not a directory, file, or symlink, nodefs
            // lookupNode will raise EINVAL. Skip these and continue.
            if (e?.errno === 28) {
              continue;
            }
            throw e;
          }
          id = child.id;
          type = FS.isChrdev(child.mode) ? 2 : // character device.
                 FS.isDir(child.mode) ? 4 :    // directory
                 FS.isLink(child.mode) ? 10 :   // symbolic link.
                 8;                            // regular file.
        }
        HEAP64[((dirp + pos)>>3)] = BigInt(id);
        HEAP64[(((dirp + pos)+(8))>>3)] = BigInt((idx + 1) * struct_size);
        HEAP16[(((dirp + pos)+(16))>>1)] = 280;
        HEAP8[(dirp + pos)+(18)] = type;
        stringToUTF8(name, dirp + pos + 19, 256);
        pos += struct_size;
      }
      FS.llseek(stream, idx * struct_size, 0);
      return pos;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  
  
  
  
  function ___syscall_ioctl(fd, op, varargs) {
  SYSCALLS.varargs = varargs;
  try {
  
      var stream = SYSCALLS.getStreamFromFD(fd);
      switch (op) {
        case 21509: {
          if (!stream.tty) return -59;
          return 0;
        }
        case 21505: {
          if (!stream.tty) return -59;
          if (stream.tty.ops.ioctl_tcgets) {
            var termios = stream.tty.ops.ioctl_tcgets(stream);
            var argp = syscallGetVarargP();
            HEAP32[((argp)>>2)] = termios.c_iflag || 0;
            HEAP32[(((argp)+(4))>>2)] = termios.c_oflag || 0;
            HEAP32[(((argp)+(8))>>2)] = termios.c_cflag || 0;
            HEAP32[(((argp)+(12))>>2)] = termios.c_lflag || 0;
            for (var i = 0; i < 32; i++) {
              HEAP8[(argp + i)+(17)] = termios.c_cc[i] || 0;
            }
            return 0;
          }
          return 0;
        }
        case 21510:
        case 21511:
        case 21512: {
          if (!stream.tty) return -59;
          return 0; // no-op, not actually adjusting terminal settings
        }
        case 21506:
        case 21507:
        case 21508: {
          if (!stream.tty) return -59;
          if (stream.tty.ops.ioctl_tcsets) {
            var argp = syscallGetVarargP();
            var c_iflag = HEAP32[((argp)>>2)];
            var c_oflag = HEAP32[(((argp)+(4))>>2)];
            var c_cflag = HEAP32[(((argp)+(8))>>2)];
            var c_lflag = HEAP32[(((argp)+(12))>>2)];
            var c_cc = []
            for (var i = 0; i < 32; i++) {
              c_cc.push(HEAP8[(argp + i)+(17)]);
            }
            return stream.tty.ops.ioctl_tcsets(stream.tty, op, { c_iflag, c_oflag, c_cflag, c_lflag, c_cc });
          }
          return 0; // no-op, not actually adjusting terminal settings
        }
        case 21519: {
          if (!stream.tty) return -59;
          var argp = syscallGetVarargP();
          HEAP32[((argp)>>2)] = 0;
          return 0;
        }
        case 21520: {
          if (!stream.tty) return -59;
          return -28; // not supported
        }
        case 21537:
        case 21531: {
          var argp = syscallGetVarargP();
          return FS.ioctl(stream, op, argp);
        }
        case 21523: {
          // TODO: in theory we should write to the winsize struct that gets
          // passed in, but for now musl doesn't read anything on it
          if (!stream.tty) return -59;
          if (stream.tty.ops.ioctl_tiocgwinsz) {
            var winsize = stream.tty.ops.ioctl_tiocgwinsz(stream.tty);
            var argp = syscallGetVarargP();
            HEAP16[((argp)>>1)] = winsize[0];
            HEAP16[(((argp)+(2))>>1)] = winsize[1];
          }
          return 0;
        }
        case 21524: {
          // TODO: technically, this ioctl call should change the window size.
          // but, since emscripten doesn't have any concept of a terminal window
          // yet, we'll just silently throw it away as we do TIOCGWINSZ
          if (!stream.tty) return -59;
          return 0;
        }
        case 21515: {
          if (!stream.tty) return -59;
          return 0;
        }
        default: return -28; // not supported
      }
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  function ___syscall_lstat64(path, buf) {
  try {
  
      path = SYSCALLS.getStr(path);
      return SYSCALLS.writeStat(buf, FS.lstat(path));
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  function ___syscall_newfstatat(dirfd, path, buf, flags) {
  try {
  
      path = SYSCALLS.getStr(path);
      var nofollow = flags & 256;
      var allowEmpty = flags & 4096;
      flags = flags & (~6400);
      path = SYSCALLS.calculateAt(dirfd, path, allowEmpty);
      return SYSCALLS.writeStat(buf, nofollow ? FS.lstat(path) : FS.stat(path));
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  
  function ___syscall_openat(dirfd, path, flags, varargs) {
  SYSCALLS.varargs = varargs;
  try {
  
      path = SYSCALLS.getStr(path);
      path = SYSCALLS.calculateAt(dirfd, path);
      var mode = varargs ? syscallGetVarargI() : 0;
      if (flags & 64) {
        mode &= ~SYSCALLS.currentUmask;
      }
      return FS.open(path, flags, mode).fd;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  function ___syscall_stat64(path, buf) {
  try {
  
      path = SYSCALLS.getStr(path);
      return SYSCALLS.writeStat(buf, FS.stat(path));
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return -e.errno;
  }
  }
  

  var __abort_js = () =>
      abort('');

  var runtimeKeepaliveCounter = 0;
  var __emscripten_runtime_keepalive_clear = () => {
      noExitRuntime = false;
      runtimeKeepaliveCounter = 0;
    };

  var timers = {
  };
  
  var clearTimers = () => {
      for (var t of Object.values(timers)) {
        clearTimeout(t.id);
      }
    };
  
  var handleException = (e) => {
      // Certain exception types we do not treat as errors since they are used for
      // internal control flow.
      // 1. ExitStatus, which is thrown by exit()
      // 2. "unwind", which is thrown by emscripten_unwind_to_js_event_loop() and others
      //    that wish to return to JS event loop.
      if (e instanceof ExitStatus || e == 'unwind') {
        return EXITSTATUS;
      }
      quit_(1, e);
    };
  
  
  var keepRuntimeAlive = () => noExitRuntime || runtimeKeepaliveCounter > 0;
  var _proc_exit = (code) => {
      EXITSTATUS = code;
      if (!keepRuntimeAlive()) {
        Module['onExit']?.(code);
        ABORT = true;
      }
      quit_(code, new ExitStatus(code));
    };
  /** @param {boolean|number=} implicit */
  var exitJS = (status, implicit) => {
      EXITSTATUS = status;
  
      _proc_exit(status);
    };
  var _exit = exitJS;
  
  
  var maybeExit = () => {
      if (!keepRuntimeAlive()) {
        try {
          _exit(EXITSTATUS);
        } catch (e) {
          handleException(e);
        }
      }
    };
  var callUserCallback = (func) => {
      if (ABORT) {
        return;
      }
      try {
        return func();
      } catch (e) {
        handleException(e);
      } finally {
        maybeExit();
      }
    };
  
  
  var _emscripten_get_now = () => performance.now();
  var __setitimer_js = (which, timeout_ms) => {
      // First, clear any existing timer.
      if (timers[which]) {
        clearTimeout(timers[which].id);
        delete timers[which];
      }
  
      // A timeout of zero simply cancels the current timeout so we have nothing
      // more to do.
      if (!timeout_ms) return 0;
  
      var id = setTimeout(() => {
        delete timers[which];
        callUserCallback(() => __emscripten_timeout(which, _emscripten_get_now()));
      }, timeout_ms);
      timers[which] = { id, timeout_ms };
      return 0;
    };

  
  var _emscripten_date_now = () => Date.now();
  
  var nowIsMonotonic = 1;
  
  var checkWasiClock = (clock_id) => clock_id >= 0 && clock_id <= 3;
  
  var INT53_MAX = 9007199254740992;
  
  var INT53_MIN = -9007199254740992;
  var bigintToI53Checked = (num) => (num < INT53_MIN || num > INT53_MAX) ? NaN : Number(num);
  
  function _clock_time_get(clk_id, ignored_precision, ptime) {
    ignored_precision = bigintToI53Checked(ignored_precision);
  
  
      if (!checkWasiClock(clk_id)) {
        return 28;
      }
      var now;
      // all wasi clocks but realtime are monotonic
      if (clk_id === 0) {
        now = _emscripten_date_now();
      } else if (nowIsMonotonic) {
        now = _emscripten_get_now();
      } else {
        return 52;
      }
      // "now" is in ms, and wasi times are in ns.
      var nsec = Math.round(now * 1000 * 1000);
      HEAP64[((ptime)>>3)] = BigInt(nsec);
      return 0;
    ;
  }

  
  function getFullscreenElement() {
      return document.fullscreenElement
             ?? document.webkitFullscreenElement
             ;
    }
  
  /** @param {number=} timeout */
  var safeSetTimeout = (func, timeout) => {
      
      return setTimeout(() => {
        
        callUserCallback(func);
      }, timeout);
    };
  
  var warnOnce = (text) => {
      warnOnce.shown ||= {};
      if (!warnOnce.shown[text]) {
        warnOnce.shown[text] = 1;
        if (ENVIRONMENT_IS_NODE) text = 'warning: ' + text;
        err(text);
      }
    };
  
  
  
  
  var Browser = {
  useWebGL:false,
  isFullscreen:false,
  pointerLock:false,
  moduleContextCreatedCallbacks:[],
  preloadedImages:{
  },
  preloadedAudios:{
  },
  getCanvas:() => Module['canvas'],
  init() {
        if (Browser.initted) return;
        Browser.initted = true;
  
        // Support for plugins that can process preloaded files. You can add more of these to
        // your app by creating and appending to preloadPlugins.
        //
        // Each plugin is asked if it can handle a file based on the file's name. If it can,
        // it is given the file's raw data. When it is done, it calls a callback with the file's
        // (possibly modified) data. For example, a plugin might decompress a file, or it
        // might create some side data structure for use later (like an Image element, etc.).
  
        var imagePlugin = {};
        imagePlugin['canHandle'] = (name) => {
          return !Module['noImageDecoding'] && /\.(jpg|jpeg|png|bmp|webp)$/i.test(name);
        };
        imagePlugin['handle'] = async (byteArray, name) => {
          var b = new Blob([byteArray], { type: Browser.getMimetype(name) });
          if (b.size !== byteArray.length) { // Safari bug #118630
            // Safari's Blob can only take an ArrayBuffer
            b = new Blob([(new Uint8Array(byteArray)).buffer], { type: Browser.getMimetype(name) });
          }
          var url = URL.createObjectURL(b);
          return new Promise((resolve, reject) => {
            var img = new Image();
            img.onload = () => {
              var canvas = /** @type {!HTMLCanvasElement} */ (document.createElement('canvas'));
              canvas.width = img.width;
              canvas.height = img.height;
              var ctx = canvas.getContext('2d');
              ctx.drawImage(img, 0, 0);
              Browser.preloadedImages[name] = canvas;
              URL.revokeObjectURL(url);
              resolve(byteArray);
            };
            img.onerror = (event) => {
              err(`Image ${url} could not be decoded`);
              reject();
            };
            img.src = url;
          });
        };
        preloadPlugins.push(imagePlugin);
  
        var audioPlugin = {};
        audioPlugin['canHandle'] = (name) => {
          return !Module['noAudioDecoding'] && name.slice(-4) in { '.ogg': 1, '.wav': 1, '.mp3': 1 };
        };
        audioPlugin['handle'] = async (byteArray, name) => {
          return new Promise((resolve, reject) => {
            var done = false;
            function finish(audio) {
              if (done) return;
              done = true;
              Browser.preloadedAudios[name] = audio;
              resolve(byteArray);
            }
            var b = new Blob([byteArray], { type: Browser.getMimetype(name) });
            var url = URL.createObjectURL(b); // XXX we never revoke this!
            var audio = new Audio();
            audio.addEventListener('canplaythrough', () => finish(audio)); // use addEventListener due to chromium bug 124926
            audio.onerror = (event) => {
              if (done) return;
              err(`warning: browser could not fully decode audio ${name}, trying slower base64 approach`);
              function encode64(data) {
                var BASE = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
                var PAD = '=';
                var ret = '';
                var leftchar = 0;
                var leftbits = 0;
                for (var byte of data) {
                  leftchar = (leftchar << 8) | byte;
                  leftbits += 8;
                  while (leftbits >= 6) {
                    var curr = (leftchar >> (leftbits-6)) & 0x3f;
                    leftbits -= 6;
                    ret += BASE[curr];
                  }
                }
                if (leftbits == 2) {
                  ret += BASE[(leftchar&3) << 4];
                  ret += PAD + PAD;
                } else if (leftbits == 4) {
                  ret += BASE[(leftchar&0xf) << 2];
                  ret += PAD;
                }
                return ret;
              }
              audio.src = 'data:audio/x-' + name.slice(-3) + ';base64,' + encode64(byteArray);
              finish(audio); // we don't wait for confirmation this worked - but it's worth trying
            };
            audio.src = url;
            // workaround for chrome bug 124926 - we do not always get oncanplaythrough or onerror
            safeSetTimeout(() => {
              finish(audio); // try to use it even though it is not necessarily ready to play
            }, 10000);
          });
        };
        preloadPlugins.push(audioPlugin);
  
        // Canvas event setup
  
        function pointerLockChange() {
          var canvas = Browser.getCanvas();
          Browser.pointerLock = document.pointerLockElement === canvas;
        }
        var canvas = Browser.getCanvas();
        if (canvas) {
          // forced aspect ratio can be enabled by defining 'forcedAspectRatio' on Module
          // Module['forcedAspectRatio'] = 4 / 3;
  
          document.addEventListener('pointerlockchange', pointerLockChange);
  
          if (Module['elementPointerLock']) {
            canvas.addEventListener('click', (ev) => {
              if (!Browser.pointerLock && Browser.getCanvas().requestPointerLock) {
                Browser.getCanvas().requestPointerLock();
                ev.preventDefault();
              }
            });
          }
        }
      },
  createContext(/** @type {HTMLCanvasElement} */ canvas, useWebGL, setInModule, webGLContextAttributes) {
        if (useWebGL && Module['ctx'] && canvas == Browser.getCanvas()) return Module['ctx']; // no need to recreate GL context if it's already been created for this canvas.
  
        var ctx;
        var contextHandle;
        if (useWebGL) {
          // For GLES2/desktop GL compatibility, adjust a few defaults to be different to WebGL defaults, so that they align better with the desktop defaults.
          var contextAttributes = {
            antialias: false,
            alpha: false,
            majorVersion: 1,
          };
  
          if (webGLContextAttributes) {
            for (var attribute in webGLContextAttributes) {
              contextAttributes[attribute] = webGLContextAttributes[attribute];
            }
          }
  
          // This check of existence of GL is here to satisfy Closure compiler, which yells if variable GL is referenced below but GL object is not
          // actually compiled in because application is not doing any GL operations. TODO: Ideally if GL is not being used, this function
          // Browser.createContext() should not even be emitted.
          if (typeof GL != 'undefined') {
            contextHandle = GL.createContext(canvas, contextAttributes);
            if (contextHandle) {
              ctx = GL.getContext(contextHandle).GLctx;
            }
          }
        } else {
          ctx = canvas.getContext('2d');
        }
  
        if (!ctx) return null;
  
        if (setInModule) {
          Module['ctx'] = ctx;
          if (useWebGL) GL.makeContextCurrent(contextHandle);
          Browser.useWebGL = useWebGL;
          Browser.moduleContextCreatedCallbacks.forEach((callback) => callback());
          Browser.init();
        }
        return ctx;
      },
  fullscreenHandlersInstalled:false,
  lockPointer:undefined,
  resizeCanvas:undefined,
  requestFullscreen(lockPointer, resizeCanvas) {
        Browser.lockPointer = lockPointer;
        Browser.resizeCanvas = resizeCanvas;
        if (typeof Browser.lockPointer == 'undefined') Browser.lockPointer = true;
        if (typeof Browser.resizeCanvas == 'undefined') Browser.resizeCanvas = false;
  
        var canvas = Browser.getCanvas();
        function fullscreenChange() {
          Browser.isFullscreen = false;
          var canvasContainer = canvas.parentNode;
          if (getFullscreenElement() === canvasContainer) {
            canvas.exitFullscreen = Browser.exitFullscreen;
            if (Browser.lockPointer) canvas.requestPointerLock();
            Browser.isFullscreen = true;
            if (Browser.resizeCanvas) {
              Browser.setFullscreenCanvasSize();
            } else {
              Browser.updateCanvasDimensions(canvas);
            }
          } else {
            // remove the full screen specific parent of the canvas again to restore the HTML structure from before going full screen
            canvasContainer.parentNode.insertBefore(canvas, canvasContainer);
            canvasContainer.parentNode.removeChild(canvasContainer);
  
            if (Browser.resizeCanvas) {
              Browser.setWindowedCanvasSize();
            } else {
              Browser.updateCanvasDimensions(canvas);
            }
          }
        }
  
        if (!Browser.fullscreenHandlersInstalled) {
          Browser.fullscreenHandlersInstalled = true;
          document.addEventListener('fullscreenchange', fullscreenChange);
          document.addEventListener('webkitfullscreenchange', fullscreenChange);
        }
  
        // create a new parent to ensure the canvas has no siblings. this allows browsers to optimize full screen performance when its parent is the full screen root
        var canvasContainer = document.createElement('div');
        canvas.parentNode.insertBefore(canvasContainer, canvas);
        canvasContainer.appendChild(canvas);
  
        // use parent of canvas as full screen root to allow aspect ratio correction (Firefox stretches the root to screen size)
        // Safari didn't support Element.requestFullscreen until 16.4
        // See: https://developer.mozilla.org/en-US/docs/Web/API/Element/requestFullscreen
        /** @suppress {checkTypes} */
        canvasContainer.requestFullscreen ??= (canvasContainer['webkitRequestFullscreen'] ? () => canvasContainer['webkitRequestFullscreen'](Element.ALLOW_KEYBOARD_INPUT) : null) ??
                                              (canvasContainer['webkitRequestFullScreen'] ? () => canvasContainer['webkitRequestFullScreen'](Element.ALLOW_KEYBOARD_INPUT) : null);
  
        canvasContainer.requestFullscreen();
      },
  exitFullscreen() {
        // This is workaround for chrome. Trying to exit from fullscreen
        // not in fullscreen state will cause 'TypeError: Document not active'
        // in chrome. See https://github.com/emscripten-core/emscripten/pull/8236
        if (!Browser.isFullscreen) {
          return false;
        }
  
        var CFS = document.exitFullscreen ?? document['webkitCancelFullScreen'];
        CFS.apply(document, []);
        return true;
      },
  safeSetTimeout(func, timeout) {
        // Legacy function, this is used by the SDL2 port so we need to keep it
        // around at least until that is updated.
        // See https://github.com/libsdl-org/SDL/pull/6304
        return safeSetTimeout(func, timeout);
      },
  getMimetype(name) {
        return {
          'jpg': 'image/jpeg',
          'jpeg': 'image/jpeg',
          'png': 'image/png',
          'bmp': 'image/bmp',
          'ogg': 'audio/ogg',
          'wav': 'audio/wav',
          'mp3': 'audio/mpeg'
        }[name.slice(name.lastIndexOf('.')+1)];
      },
  getUserMedia(func) {
        return navigator.mediaDevices.getUserMedia(func);
      },
  getMouseWheelDelta(event) {
        var delta = 0;
        switch (event.type) {
          case 'DOMMouseScroll':
            // 3 lines make up a step
            delta = event.detail / 3;
            break;
          case 'mousewheel':
            // 120 units make up a step
            delta = event.wheelDelta / 120;
            break;
          case 'wheel':
            delta = event.deltaY
            switch (event.deltaMode) {
              case 0:
                // DOM_DELTA_PIXEL: 100 pixels make up a step
                delta /= 100;
                break;
              case 1:
                // DOM_DELTA_LINE: 3 lines make up a step
                delta /= 3;
                break;
              case 2:
                // DOM_DELTA_PAGE: A page makes up 80 steps
                delta *= 80;
                break;
              default:
                abort('unrecognized mouse wheel delta mode: ' + event.deltaMode);
            }
            break;
          default:
            abort('unrecognized mouse wheel event: ' + event.type);
        }
        return delta;
      },
  mouseX:0,
  mouseY:0,
  mouseMovementX:0,
  mouseMovementY:0,
  touches:{
  },
  lastTouches:{
  },
  calculateMouseCoords(pageX, pageY) {
        // Calculate the movement based on the changes
        // in the coordinates.
        var canvas = Browser.getCanvas();
        var rect = canvas.getBoundingClientRect();
  
        var adjustedX = pageX - (window.scrollX + rect.left);
        var adjustedY = pageY - (window.scrollY + rect.top);
  
        // the canvas might be CSS-scaled compared to its backbuffer;
        // SDL-using content will want mouse coordinates in terms
        // of backbuffer units.
        adjustedX = adjustedX * (canvas.width / rect.width);
        adjustedY = adjustedY * (canvas.height / rect.height);
  
        return { x: adjustedX, y: adjustedY };
      },
  setMouseCoords(pageX, pageY) {
        const {x, y} = Browser.calculateMouseCoords(pageX, pageY);
        Browser.mouseMovementX = x - Browser.mouseX;
        Browser.mouseMovementY = y - Browser.mouseY;
        Browser.mouseX = x;
        Browser.mouseY = y;
      },
  calculateMouseEvent(event) { // event should be mousemove, mousedown or mouseup
        if (Browser.pointerLock) {
          // When the pointer is locked, calculate the coordinates
          // based on the movement of the mouse.
          Browser.mouseMovementX = event.movementX;
          Browser.mouseMovementY = event.movementY;
  
          // add the mouse delta to the current absolute mouse position
          Browser.mouseX += Browser.mouseMovementX;
          Browser.mouseY += Browser.mouseMovementY;
        } else {
          if (event.type === 'touchstart' || event.type === 'touchend' || event.type === 'touchmove') {
            var touch = event.touch;
            if (touch === undefined) {
              return; // the 'touch' property is only defined in SDL
  
            }
            var coords = Browser.calculateMouseCoords(touch.pageX, touch.pageY);
  
            if (event.type === 'touchstart') {
              Browser.lastTouches[touch.identifier] = coords;
              Browser.touches[touch.identifier] = coords;
            } else if (event.type === 'touchend' || event.type === 'touchmove') {
              var last = Browser.touches[touch.identifier];
              last ||= coords;
              Browser.lastTouches[touch.identifier] = last;
              Browser.touches[touch.identifier] = coords;
            }
            return;
          }
  
          Browser.setMouseCoords(event.pageX, event.pageY);
        }
      },
  resizeListeners:[],
  updateResizeListeners() {
        var canvas = Browser.getCanvas();
        Browser.resizeListeners.forEach((listener) => listener(canvas.width, canvas.height));
      },
  setCanvasSize(width, height, noUpdates) {
        var canvas = Browser.getCanvas();
        Browser.updateCanvasDimensions(canvas, width, height);
        if (!noUpdates) Browser.updateResizeListeners();
      },
  windowedWidth:0,
  windowedHeight:0,
  setFullscreenCanvasSize() {
        // check if SDL is available
        if (typeof SDL != 'undefined') {
          var flags = HEAPU32[((SDL.screen)>>2)];
          flags = flags | 0x00800000; // set SDL_FULLSCREEN flag
          HEAP32[((SDL.screen)>>2)] = flags;
        }
        Browser.updateCanvasDimensions(Browser.getCanvas());
        Browser.updateResizeListeners();
      },
  setWindowedCanvasSize() {
        // check if SDL is available
        if (typeof SDL != 'undefined') {
          var flags = HEAPU32[((SDL.screen)>>2)];
          flags = flags & ~0x00800000; // clear SDL_FULLSCREEN flag
          HEAP32[((SDL.screen)>>2)] = flags;
        }
        Browser.updateCanvasDimensions(Browser.getCanvas());
        Browser.updateResizeListeners();
      },
  updateCanvasDimensions(canvas, wNative, hNative) {
        if (wNative && hNative) {
          canvas.widthNative = wNative;
          canvas.heightNative = hNative;
        } else {
          wNative = canvas.widthNative;
          hNative = canvas.heightNative;
        }
        var w = wNative;
        var h = hNative;
        if ((getFullscreenElement() === canvas.parentNode) && (typeof screen != 'undefined')) {
           var factor = Math.min(screen.width / w, screen.height / h);
           w = Math.round(w * factor);
           h = Math.round(h * factor);
        }
        if (Browser.resizeCanvas) {
          if (canvas.width  != w) canvas.width  = w;
          if (canvas.height != h) canvas.height = h;
          if (typeof canvas.style != 'undefined') {
            canvas.style.removeProperty( 'width');
            canvas.style.removeProperty('height');
          }
        } else {
          if (canvas.width  != wNative) canvas.width  = wNative;
          if (canvas.height != hNative) canvas.height = hNative;
          if (typeof canvas.style != 'undefined') {
            if (w != wNative || h != hNative) {
              canvas.style.setProperty( 'width', w + 'px', 'important');
              canvas.style.setProperty('height', h + 'px', 'important');
            } else {
              canvas.style.removeProperty( 'width');
              canvas.style.removeProperty('height');
            }
          }
        }
      },
  };
  
  
  
  var EGL = {
  errorCode:12288,
  defaultDisplayInitialized:false,
  currentContext:0,
  currentReadSurface:0,
  currentDrawSurface:0,
  contextAttributes:{
  alpha:false,
  depth:false,
  stencil:false,
  antialias:false,
  },
  stringCache:{
  },
  setErrorCode(code) {
        EGL.errorCode = code;
      },
  chooseConfig(display, attribList, config, config_size, numConfigs) {
        if (display != 62000) {
          EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
          return 0;
        }
  
        if (attribList) {
          // read attribList if it is non-null
          for (;;) {
            var param = HEAP32[((attribList)>>2)];
            if (param == 0x3021 /*EGL_ALPHA_SIZE*/) {
              var alphaSize = HEAP32[(((attribList)+(4))>>2)];
              EGL.contextAttributes.alpha = (alphaSize > 0);
            } else if (param == 0x3025 /*EGL_DEPTH_SIZE*/) {
              var depthSize = HEAP32[(((attribList)+(4))>>2)];
              EGL.contextAttributes.depth = (depthSize > 0);
            } else if (param == 0x3026 /*EGL_STENCIL_SIZE*/) {
              var stencilSize = HEAP32[(((attribList)+(4))>>2)];
              EGL.contextAttributes.stencil = (stencilSize > 0);
            } else if (param == 0x3031 /*EGL_SAMPLES*/) {
              var samples = HEAP32[(((attribList)+(4))>>2)];
              EGL.contextAttributes.antialias = (samples > 0);
            } else if (param == 0x3032 /*EGL_SAMPLE_BUFFERS*/) {
              var samples = HEAP32[(((attribList)+(4))>>2)];
              EGL.contextAttributes.antialias = (samples == 1);
            } else if (param == 0x3100 /*EGL_CONTEXT_PRIORITY_LEVEL_IMG*/) {
              var requestedPriority = HEAP32[(((attribList)+(4))>>2)];
              EGL.contextAttributes.lowLatency = (requestedPriority != 0x3103 /*EGL_CONTEXT_PRIORITY_LOW_IMG*/);
            } else if (param == 0x3038 /*EGL_NONE*/) {
                break;
            }
            attribList += 8;
          }
        }
  
        if ((!config || !config_size) && !numConfigs) {
          EGL.setErrorCode(0x300C /* EGL_BAD_PARAMETER */);
          return 0;
        }
        if (numConfigs) {
          HEAP32[((numConfigs)>>2)] = 1; // Total number of supported configs: 1.
        }
        if (config && config_size > 0) {
          HEAPU32[((config)>>2)] = 62002;
        }
  
        EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
        return 1;
      },
  };
  var _eglBindAPI = (api) => {
      if (api == 0x30A0 /* EGL_OPENGL_ES_API */) {
        EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
        return 1;
      }
      // if (api == 0x30A1 /* EGL_OPENVG_API */ || api == 0x30A2 /* EGL_OPENGL_API */) {
      EGL.setErrorCode(0x300C /* EGL_BAD_PARAMETER */);
      return 0;
    };

  var _eglChooseConfig = (display, attrib_list, configs, config_size, numConfigs) =>
      EGL.chooseConfig(display, attrib_list, configs, config_size, numConfigs);

  var GLctx;
  
  var webgl_enable_ANGLE_instanced_arrays = (ctx) => {
      // Extension available in WebGL 1 from Firefox 26 and Google Chrome 30 onwards. Core feature in WebGL 2.
      var ext = ctx.getExtension('ANGLE_instanced_arrays');
      // Because this extension is a core function in WebGL 2, assign the extension entry points in place of
      // where the core functions will reside in WebGL 2. This way the calling code can call these without
      // having to dynamically branch depending if running against WebGL 1 or WebGL 2.
      if (ext) {
        ctx['vertexAttribDivisor'] = (index, divisor) => ext['vertexAttribDivisorANGLE'](index, divisor);
        ctx['drawArraysInstanced'] = (mode, first, count, primcount) => ext['drawArraysInstancedANGLE'](mode, first, count, primcount);
        ctx['drawElementsInstanced'] = (mode, count, type, indices, primcount) => ext['drawElementsInstancedANGLE'](mode, count, type, indices, primcount);
        return 1;
      }
    };
  
  var webgl_enable_OES_vertex_array_object = (ctx) => {
      // Extension available in WebGL 1 from Firefox 25 and WebKit 536.28/desktop Safari 6.0.3 onwards. Core feature in WebGL 2.
      var ext = ctx.getExtension('OES_vertex_array_object');
      if (ext) {
        ctx['createVertexArray'] = () => ext['createVertexArrayOES']();
        ctx['deleteVertexArray'] = (vao) => ext['deleteVertexArrayOES'](vao);
        ctx['bindVertexArray'] = (vao) => ext['bindVertexArrayOES'](vao);
        ctx['isVertexArray'] = (vao) => ext['isVertexArrayOES'](vao);
        return 1;
      }
    };
  
  var webgl_enable_WEBGL_draw_buffers = (ctx) => {
      // Extension available in WebGL 1 from Firefox 28 onwards. Core feature in WebGL 2.
      var ext = ctx.getExtension('WEBGL_draw_buffers');
      if (ext) {
        ctx['drawBuffers'] = (n, bufs) => ext['drawBuffersWEBGL'](n, bufs);
        return 1;
      }
    };
  
  var webgl_enable_EXT_polygon_offset_clamp = (ctx) =>
      !!(ctx.extPolygonOffsetClamp = ctx.getExtension('EXT_polygon_offset_clamp'));
  
  var webgl_enable_EXT_clip_control = (ctx) =>
      !!(ctx.extClipControl = ctx.getExtension('EXT_clip_control'));
  
  var webgl_enable_WEBGL_polygon_mode = (ctx) =>
      !!(ctx.webglPolygonMode = ctx.getExtension('WEBGL_polygon_mode'));
  
  var webgl_enable_WEBGL_multi_draw = (ctx) =>
      // Closure is expected to be allowed to minify the '.multiDrawWebgl' property, so not accessing it quoted.
      !!(ctx.multiDrawWebgl = ctx.getExtension('WEBGL_multi_draw'));
  
  var getEmscriptenSupportedExtensions = (ctx) => {
      // Restrict the list of advertised extensions to those that we actually
      // support.
      var supportedExtensions = [
        // WebGL 1 extensions
        'ANGLE_instanced_arrays',
        'EXT_blend_minmax',
        'EXT_disjoint_timer_query',
        'EXT_frag_depth',
        'EXT_shader_texture_lod',
        'EXT_sRGB',
        'OES_element_index_uint',
        'OES_fbo_render_mipmap',
        'OES_standard_derivatives',
        'OES_texture_float',
        'OES_texture_half_float',
        'OES_texture_half_float_linear',
        'OES_vertex_array_object',
        'WEBGL_color_buffer_float',
        'WEBGL_depth_texture',
        'WEBGL_draw_buffers',
        // WebGL 1 and WebGL 2 extensions
        'EXT_clip_control',
        'EXT_color_buffer_half_float',
        'EXT_depth_clamp',
        'EXT_float_blend',
        'EXT_polygon_offset_clamp',
        'EXT_texture_compression_bptc',
        'EXT_texture_compression_rgtc',
        'EXT_texture_filter_anisotropic',
        'KHR_parallel_shader_compile',
        'OES_texture_float_linear',
        'WEBGL_blend_func_extended',
        'WEBGL_compressed_texture_astc',
        'WEBGL_compressed_texture_etc',
        'WEBGL_compressed_texture_etc1',
        'WEBGL_compressed_texture_s3tc',
        'WEBGL_compressed_texture_s3tc_srgb',
        'WEBGL_debug_renderer_info',
        'WEBGL_debug_shaders',
        'WEBGL_lose_context',
        'WEBGL_multi_draw',
        'WEBGL_polygon_mode'
      ];
      // .getSupportedExtensions() can return null if context is lost, so coerce to empty array.
      return ctx.getSupportedExtensions()?.filter(ext => supportedExtensions.includes(ext)) ?? [];
    };
  
  
  
  
  var GL = {
  counter:1,
  buffers:[],
  programs:[],
  framebuffers:[],
  renderbuffers:[],
  textures:[],
  shaders:[],
  vaos:[],
  contexts:[],
  offscreenCanvases:{
  },
  queries:[],
  stringCache:{
  },
  unpackAlignment:4,
  unpackRowLength:0,
  recordError:(errorCode) => {
        if (!GL.lastError) {
          GL.lastError = errorCode;
        }
      },
  getNewId:(table) => {
        var ret = GL.counter++;
        for (var i = table.length; i < ret; i++) {
          table[i] = null;
        }
        return ret;
      },
  genObject:(n, buffers, createFunction, objectTable
        ) => {
        for (var i = 0; i < n; i++) {
          var buffer = GLctx[createFunction]();
          var id = buffer && GL.getNewId(objectTable);
          if (buffer) {
            buffer.name = id;
            objectTable[id] = buffer;
          } else {
            GL.recordError(0x502 /* GL_INVALID_OPERATION */);
          }
          HEAP32[(((buffers)+(i*4))>>2)] = id;
        }
      },
  getSource:(shader, count, string, length) => {
        var source = '';
        for (var i = 0; i < count; ++i) {
          var len = length ? HEAPU32[(((length)+(i*4))>>2)] : undefined;
          source += UTF8ToString(HEAPU32[(((string)+(i*4))>>2)], len);
        }
        return source;
      },
  createContext:(/** @type {HTMLCanvasElement} */ canvas, webGLContextAttributes) => {
  
        // BUG: Workaround Safari WebGL issue: After successfully acquiring WebGL
        // context on a canvas, calling .getContext() will always return that
        // context independent of which 'webgl' or 'webgl2'
        // context version was passed. See:
        //   https://webkit.org/b/222758
        // and:
        //   https://github.com/emscripten-core/emscripten/issues/13295.
        // TODO: Once the bug is fixed and shipped in Safari, adjust the Safari
        // version field in above check.
        if (!canvas.getContextSafariWebGL2Fixed) {
          canvas.getContextSafariWebGL2Fixed = canvas.getContext;
          /** @type {function(this:HTMLCanvasElement, string, (Object|null)=): (Object|null)} */
          function fixedGetContext(ver, attrs) {
            var gl = canvas.getContextSafariWebGL2Fixed(ver, attrs);
            return ((ver == 'webgl') == (gl instanceof WebGLRenderingContext)) ? gl : null;
          }
          canvas.getContext = fixedGetContext;
        }
  
        var ctx =
          canvas.getContext('webgl', webGLContextAttributes);
  
        if (!ctx) return 0;
  
        var handle = GL.registerContext(ctx, webGLContextAttributes);
  
        return handle;
      },
  registerContext:(ctx, webGLContextAttributes) => {
        // without pthreads a context is just an integer ID
        var handle = GL.getNewId(GL.contexts);
  
        var context = {
          handle,
          attributes: webGLContextAttributes,
          version: webGLContextAttributes.majorVersion,
          GLctx: ctx
        };
  
        // Store the created context object so that we can access the context
        // given a canvas without having to pass the parameters again.
        if (ctx.canvas) ctx.canvas.GLctxObject = context;
        GL.contexts[handle] = context;
        if (typeof webGLContextAttributes.enableExtensionsByDefault == 'undefined' || webGLContextAttributes.enableExtensionsByDefault) {
          GL.initExtensions(context);
        }
  
        return handle;
      },
  makeContextCurrent:(contextHandle) => {
  
        // Active Emscripten GL layer context object.
        GL.currentContext = GL.contexts[contextHandle];
        // Active WebGL context object.
        Module['ctx'] = GLctx = GL.currentContext?.GLctx;
        return !(contextHandle && !GLctx);
      },
  getContext:(contextHandle) => {
        return GL.contexts[contextHandle];
      },
  deleteContext:(contextHandle) => {
        if (GL.currentContext === GL.contexts[contextHandle]) {
          GL.currentContext = null;
        }
        if (typeof JSEvents == 'object') {
          // Release all JS event handlers on the DOM element that the GL context is
          // associated with since the context is now deleted.
          JSEvents.removeAllHandlersOnTarget(GL.contexts[contextHandle].GLctx.canvas);
        }
        // Make sure the canvas object no longer refers to the context object so
        // there are no GC surprises.
        if (GL.contexts[contextHandle]?.GLctx.canvas) {
          GL.contexts[contextHandle].GLctx.canvas.GLctxObject = undefined;
        }
        GL.contexts[contextHandle] = null;
      },
  initExtensions:(context) => {
        // If this function is called without a specific context object, init the
        // extensions of the currently active context.
        context ||= GL.currentContext;
  
        if (context.initExtensionsDone) return;
        context.initExtensionsDone = true;
  
        var GLctx = context.GLctx;
  
        // Detect the presence of a few extensions manually, since the GL interop
        // layer itself will need to know if they exist.
  
        // Extensions that are available in both WebGL 1 and WebGL 2
        webgl_enable_WEBGL_multi_draw(GLctx);
        webgl_enable_EXT_polygon_offset_clamp(GLctx);
        webgl_enable_EXT_clip_control(GLctx);
        webgl_enable_WEBGL_polygon_mode(GLctx);
        // Extensions that are only available in WebGL 1 (the calls will be no-ops
        // if called on a WebGL 2 context active)
        webgl_enable_ANGLE_instanced_arrays(GLctx);
        webgl_enable_OES_vertex_array_object(GLctx);
        webgl_enable_WEBGL_draw_buffers(GLctx);
        {
          GLctx.disjointTimerQueryExt = GLctx.getExtension('EXT_disjoint_timer_query');
        }
  
        for (var ext of getEmscriptenSupportedExtensions(GLctx)) {
          // WEBGL_lose_context, WEBGL_debug_renderer_info and WEBGL_debug_shaders
          // are not enabled by default.
          if (!ext.includes('lose_context') && !ext.includes('debug')) {
            // Call .getExtension() to enable that extension permanently.
            GLctx.getExtension(ext);
          }
        }
      },
  };
  
  
  var _eglCreateContext = (display, config, hmm, contextAttribs) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
  
      // EGL 1.4 spec says default EGL_CONTEXT_CLIENT_VERSION is GLES1, but this is not supported by Emscripten.
      // So user must pass EGL_CONTEXT_CLIENT_VERSION == 2 to initialize EGL.
      var glesContextVersion = 1;
      for (;;) {
        var param = HEAP32[((contextAttribs)>>2)];
        if (param == 0x3098 /*EGL_CONTEXT_CLIENT_VERSION*/) {
          glesContextVersion = HEAP32[(((contextAttribs)+(4))>>2)];
        } else if (param == 0x3038 /*EGL_NONE*/) {
          break;
        } else {
          /* EGL1.4 specifies only EGL_CONTEXT_CLIENT_VERSION as supported attribute */
          EGL.setErrorCode(0x3004 /*EGL_BAD_ATTRIBUTE*/);
          return 0;
        }
        contextAttribs += 8;
      }
      if (glesContextVersion != 2) {
        EGL.setErrorCode(0x3005 /* EGL_BAD_CONFIG */);
        return 0; /* EGL_NO_CONTEXT */
      }
  
      EGL.contextAttributes.majorVersion = glesContextVersion - 1; // WebGL 1 is GLES 2, WebGL2 is GLES3
      EGL.contextAttributes.minorVersion = 0;
  
      EGL.context = GL.createContext(Browser.getCanvas(), EGL.contextAttributes);
  
      if (EGL.context != 0) {
        EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
  
        // Run callbacks so that GL emulation works
        GL.makeContextCurrent(EGL.context);
        Browser.useWebGL = true;
        Browser.moduleContextCreatedCallbacks.forEach((callback) => callback());
  
        // Note: This function only creates a context, but it shall not make it active.
        GL.makeContextCurrent(null);
        return 62004;
      } else {
        EGL.setErrorCode(0x3009 /* EGL_BAD_MATCH */); // By the EGL 1.4 spec, an implementation that does not support GLES2 (WebGL in this case), this error code is set.
        return 0; /* EGL_NO_CONTEXT */
      }
    };

  var _eglCreateWindowSurface = (display, config, win, attrib_list) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      if (config != 62002) {
        EGL.setErrorCode(0x3005 /* EGL_BAD_CONFIG */);
        return 0;
      }
      // TODO: Examine attrib_list! Parameters that can be present there are:
      // - EGL_RENDER_BUFFER (must be EGL_BACK_BUFFER)
      // - EGL_VG_COLORSPACE (can't be set)
      // - EGL_VG_ALPHA_FORMAT (can't be set)
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 62006; /* Magic ID for Emscripten 'default surface' */
    };

  
  var _eglDestroyContext = (display, context) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      if (context != 62004) {
        EGL.setErrorCode(0x3006 /* EGL_BAD_CONTEXT */);
        return 0;
      }
  
      GL.deleteContext(EGL.context);
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      if (EGL.currentContext == context) {
        EGL.currentContext = 0;
      }
      return 1 /* EGL_TRUE */;
    };

  var _eglDestroySurface = (display, surface) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      if (surface != 62006 /* Magic ID for the only EGLSurface supported by Emscripten */) {
        EGL.setErrorCode(0x300D /* EGL_BAD_SURFACE */);
        return 1;
      }
      if (EGL.currentReadSurface == surface) {
        EGL.currentReadSurface = 0;
      }
      if (EGL.currentDrawSurface == surface) {
        EGL.currentDrawSurface = 0;
      }
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1; /* Magic ID for Emscripten 'default surface' */
    };

  
  var _eglGetConfigAttrib = (display, config, attribute, value) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      if (config != 62002) {
        EGL.setErrorCode(0x3005 /* EGL_BAD_CONFIG */);
        return 0;
      }
      if (!value) {
        EGL.setErrorCode(0x300C /* EGL_BAD_PARAMETER */);
        return 0;
      }
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      switch (attribute) {
      case 0x3020: // EGL_BUFFER_SIZE
        HEAP32[((value)>>2)] = EGL.contextAttributes.alpha ? 32 : 24;
        return 1;
      case 0x3021: // EGL_ALPHA_SIZE
        HEAP32[((value)>>2)] = EGL.contextAttributes.alpha ? 8 : 0;
        return 1;
      case 0x3022: // EGL_BLUE_SIZE
        HEAP32[((value)>>2)] = 8;
        return 1;
      case 0x3023: // EGL_GREEN_SIZE
        HEAP32[((value)>>2)] = 8;
        return 1;
      case 0x3024: // EGL_RED_SIZE
        HEAP32[((value)>>2)] = 8;
        return 1;
      case 0x3025: // EGL_DEPTH_SIZE
        HEAP32[((value)>>2)] = EGL.contextAttributes.depth ? 24 : 0;
        return 1;
      case 0x3026: // EGL_STENCIL_SIZE
        HEAP32[((value)>>2)] = EGL.contextAttributes.stencil ? 8 : 0;
        return 1;
      case 0x3027: // EGL_CONFIG_CAVEAT
        // We can return here one of EGL_NONE (0x3038), EGL_SLOW_CONFIG (0x3050) or EGL_NON_CONFORMANT_CONFIG (0x3051).
        HEAP32[((value)>>2)] = 0x3038;
        return 1;
      case 0x3028: // EGL_CONFIG_ID
        HEAP32[((value)>>2)] = 62002;
        return 1;
      case 0x3029: // EGL_LEVEL
        HEAP32[((value)>>2)] = 0;
        return 1;
      case 0x302A: // EGL_MAX_PBUFFER_HEIGHT
        HEAP32[((value)>>2)] = 4096;
        return 1;
      case 0x302B: // EGL_MAX_PBUFFER_PIXELS
        HEAP32[((value)>>2)] = 16777216;
        return 1;
      case 0x302C: // EGL_MAX_PBUFFER_WIDTH
        HEAP32[((value)>>2)] = 4096;
        return 1;
      case 0x302D: // EGL_NATIVE_RENDERABLE
        HEAP32[((value)>>2)] = 0;
        return 1;
      case 0x302E: // EGL_NATIVE_VISUAL_ID
        HEAP32[((value)>>2)] = 0;
        return 1;
      case 0x302F: // EGL_NATIVE_VISUAL_TYPE
        HEAP32[((value)>>2)] = 0x3038;
        return 1;
      case 0x3031: // EGL_SAMPLES
        HEAP32[((value)>>2)] = EGL.contextAttributes.antialias ? 4 : 0;
        return 1;
      case 0x3032: // EGL_SAMPLE_BUFFERS
        HEAP32[((value)>>2)] = EGL.contextAttributes.antialias ? 1 : 0;
        return 1;
      case 0x3033: // EGL_SURFACE_TYPE
        HEAP32[((value)>>2)] = 0x4;
        return 1;
      case 0x3034: // EGL_TRANSPARENT_TYPE
        // If this returns EGL_TRANSPARENT_RGB (0x3052), transparency is used through color-keying. No such thing applies to Emscripten canvas.
        HEAP32[((value)>>2)] = 0x3038;
        return 1;
      case 0x3035: // EGL_TRANSPARENT_BLUE_VALUE
      case 0x3036: // EGL_TRANSPARENT_GREEN_VALUE
      case 0x3037: // EGL_TRANSPARENT_RED_VALUE
        // "If EGL_TRANSPARENT_TYPE is EGL_NONE, then the values for EGL_TRANSPARENT_RED_VALUE, EGL_TRANSPARENT_GREEN_VALUE, and EGL_TRANSPARENT_BLUE_VALUE are undefined."
        HEAP32[((value)>>2)] = -1;
        return 1;
      case 0x3039: // EGL_BIND_TO_TEXTURE_RGB
      case 0x303A: // EGL_BIND_TO_TEXTURE_RGBA
        HEAP32[((value)>>2)] = 0;
        return 1;
      case 0x303B: // EGL_MIN_SWAP_INTERVAL
        HEAP32[((value)>>2)] = 0;
        return 1;
      case 0x303C: // EGL_MAX_SWAP_INTERVAL
        HEAP32[((value)>>2)] = 1;
        return 1;
      case 0x303D: // EGL_LUMINANCE_SIZE
      case 0x303E: // EGL_ALPHA_MASK_SIZE
        HEAP32[((value)>>2)] = 0;
        return 1;
      case 0x303F: // EGL_COLOR_BUFFER_TYPE
        // EGL has two types of buffers: EGL_RGB_BUFFER and EGL_LUMINANCE_BUFFER.
        HEAP32[((value)>>2)] = 0x308E;
        return 1;
      case 0x3040: // EGL_RENDERABLE_TYPE
        // A bit combination of EGL_OPENGL_ES_BIT,EGL_OPENVG_BIT,EGL_OPENGL_ES2_BIT and EGL_OPENGL_BIT.
        HEAP32[((value)>>2)] = 0x4;
        return 1;
      case 0x3042: // EGL_CONFORMANT
        // "EGL_CONFORMANT is a mask indicating if a client API context created with respect to the corresponding EGLConfig will pass the required conformance tests for that API."
        HEAP32[((value)>>2)] = 0;
        return 1;
      default:
        EGL.setErrorCode(0x3004 /* EGL_BAD_ATTRIBUTE */);
        return 0;
      }
    };

  var _eglGetDisplay = (nativeDisplayType) => {
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      // Emscripten EGL implementation "emulates" X11, and eglGetDisplay is
      // expected to accept/receive a pointer to an X11 Display object (or
      // EGL_DEFAULT_DISPLAY).
      if (nativeDisplayType != 0 /* EGL_DEFAULT_DISPLAY */ && nativeDisplayType != 1 /* see library_xlib.js */) {
        return 0; // EGL_NO_DISPLAY
      }
      return 62000;
    };

  var _eglGetError = () => EGL.errorCode;

  
  var _eglInitialize = (display, majorVersion, minorVersion) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      if (majorVersion) {
        HEAP32[((majorVersion)>>2)] = 1; // Advertise EGL Major version: '1'
      }
      if (minorVersion) {
        HEAP32[((minorVersion)>>2)] = 4; // Advertise EGL Minor version: '4'
      }
      EGL.defaultDisplayInitialized = true;
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1;
    };

  
  var _eglMakeCurrent = (display, draw, read, context) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0 /* EGL_FALSE */;
      }
      //\todo An EGL_NOT_INITIALIZED error is generated if EGL is not initialized for dpy.
      if (context != 0 && context != 62004) {
        EGL.setErrorCode(0x3006 /* EGL_BAD_CONTEXT */);
        return 0;
      }
      if ((read != 0 && read != 62006) || (draw != 0 && draw != 62006 /* Magic ID for Emscripten 'default surface' */)) {
        EGL.setErrorCode(0x300D /* EGL_BAD_SURFACE */);
        return 0;
      }
  
      GL.makeContextCurrent(context ? EGL.context : null);
  
      EGL.currentContext = context;
      EGL.currentDrawSurface = draw;
      EGL.currentReadSurface = read;
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1 /* EGL_TRUE */;
    };

  
  
  var stringToNewUTF8 = (str) => {
      var size = lengthBytesUTF8(str) + 1;
      var ret = _malloc(size);
      if (ret) stringToUTF8(str, ret, size);
      return ret;
    };
  
  var _eglQueryString = (display, name) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      //\todo An EGL_NOT_INITIALIZED error is generated if EGL is not initialized for dpy.
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      if (EGL.stringCache[name]) return EGL.stringCache[name];
      var ret;
      switch (name) {
        case 0x3053 /* EGL_VENDOR */: ret = stringToNewUTF8('Emscripten'); break;
        case 0x3054 /* EGL_VERSION */: ret = stringToNewUTF8('1.4 Emscripten EGL'); break;
        case 0x3055 /* EGL_EXTENSIONS */:  ret = stringToNewUTF8(''); break; // Currently not supporting any EGL extensions.
        case 0x308D /* EGL_CLIENT_APIS */: ret = stringToNewUTF8('OpenGL_ES'); break;
        default:
          EGL.setErrorCode(0x300C /* EGL_BAD_PARAMETER */);
          return 0;
      }
      EGL.stringCache[name] = ret;
      return ret;
    };

  
  var _eglSwapBuffers = (dpy, surface) => {
      if (!EGL.defaultDisplayInitialized) {
        EGL.setErrorCode(0x3001 /* EGL_NOT_INITIALIZED */);
      } else if (!GLctx) {
        EGL.setErrorCode(0x3002 /* EGL_BAD_ACCESS */);
      } else if (GLctx.isContextLost()) {
        EGL.setErrorCode(0x300E /* EGL_CONTEXT_LOST */);
      } else {
        // According to documentation this does an implicit flush.
        // Due to discussion at https://github.com/emscripten-core/emscripten/pull/1871
        // the flush was removed since this _may_ result in slowing code down.
        //_glFlush();
        EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
        return 1 /* EGL_TRUE */;
      }
      return 0 /* EGL_FALSE */;
    };

  
  
  
  
    /**
   * @param {number=} arg
   * @param {boolean=} noSetTiming
   */
  var setMainLoop = (iterFunc, fps, simulateInfiniteLoop, arg, noSetTiming) => {
      MainLoop.func = iterFunc;
      MainLoop.arg = arg;
  
      var thisMainLoopId = MainLoop.currentlyRunningMainloop;
      function checkIsRunning() {
        if (thisMainLoopId < MainLoop.currentlyRunningMainloop) {
          
          maybeExit();
          return false;
        }
        return true;
      }
  
      // We create the loop runner here but it is not actually running until
      // _emscripten_set_main_loop_timing is called (which might happen at a
      // later time).  This member signifies that the current runner has not
      // yet been started so that we can call runtimeKeepalivePush when it
      // gets its timing set for the first time.
      MainLoop.running = false;
      MainLoop.runner = function MainLoop_runner() {
        if (ABORT) return;
        if (MainLoop.queue.length > 0) {
          var start = Date.now();
          var blocker = MainLoop.queue.shift();
          blocker.func(blocker.arg);
          if (MainLoop.remainingBlockers) {
            var remaining = MainLoop.remainingBlockers;
            var next = remaining%1 == 0 ? remaining-1 : Math.floor(remaining);
            if (blocker.counted) {
              MainLoop.remainingBlockers = next;
            } else {
              // not counted, but move the progress along a tiny bit
              next = next + 0.5; // do not steal all the next one's progress
              MainLoop.remainingBlockers = (8*remaining + next)/9;
            }
          }
          MainLoop.updateStatus();
  
          // catches pause/resume main loop from blocker execution
          if (!checkIsRunning()) return;
  
          setTimeout(MainLoop.runner, 0);
          return;
        }
  
        // catch pauses from non-main loop sources
        if (!checkIsRunning()) return;
  
        // Implement very basic swap interval control
        MainLoop.currentFrameNumber = MainLoop.currentFrameNumber + 1 | 0;
        if (MainLoop.timingMode == 1 && MainLoop.timingValue > 1 && MainLoop.currentFrameNumber % MainLoop.timingValue != 0) {
          // Not the scheduled time to render this frame - skip.
          MainLoop.scheduler();
          return;
        } else if (MainLoop.timingMode == 0) {
          MainLoop.tickStartTime = _emscripten_get_now();
        }
  
        MainLoop.runIter(iterFunc);
  
        // catch pauses from the main loop itself
        if (!checkIsRunning()) return;
  
        MainLoop.scheduler();
      }
  
      if (!noSetTiming) {
        if (fps > 0) {
          _emscripten_set_main_loop_timing(0, 1000.0 / fps);
        } else {
          // Do rAF by rendering each frame (no decimating)
          _emscripten_set_main_loop_timing(1, 1);
        }
  
        MainLoop.scheduler();
      }
  
      if (simulateInfiniteLoop) {
        throw 'unwind';
      }
    };
  
  
  var MainLoop = {
  running:false,
  scheduler:null,
  currentlyRunningMainloop:0,
  func:null,
  arg:0,
  timingMode:0,
  timingValue:0,
  currentFrameNumber:0,
  queue:[],
  preMainLoop:[],
  postMainLoop:[],
  pause() {
        MainLoop.scheduler = null;
        // Incrementing this signals the previous main loop that it's now become old, and it must return.
        MainLoop.currentlyRunningMainloop++;
      },
  resume() {
        MainLoop.currentlyRunningMainloop++;
        var timingMode = MainLoop.timingMode;
        var timingValue = MainLoop.timingValue;
        var func = MainLoop.func;
        MainLoop.func = null;
        // do not set timing and call scheduler, we will do it on the next lines
        setMainLoop(func, 0, false, MainLoop.arg, true);
        _emscripten_set_main_loop_timing(timingMode, timingValue);
        MainLoop.scheduler();
      },
  updateStatus() {
        if (Module['setStatus']) {
          var message = Module['statusMessage'] || 'Please wait...';
          var remaining = MainLoop.remainingBlockers ?? 0;
          var expected = MainLoop.expectedBlockers ?? 0;
          if (remaining) {
            if (remaining < expected) {
              Module['setStatus'](`{message} ({expected - remaining}/{expected})`);
            } else {
              Module['setStatus'](message);
            }
          } else {
            Module['setStatus']('');
          }
        }
      },
  init() {
      },
  runIter(func) {
        if (ABORT) return;
        for (var pre of MainLoop.preMainLoop) {
          if (pre() === false) {
            return; // |return false| skips a frame
          }
        }
        callUserCallback(func);
        for (var post of MainLoop.postMainLoop) {
          post();
        }
      },
  nextRAF:0,
  fakeRequestAnimationFrame(func) {
        // try to keep 60fps between calls to here
        var now = Date.now();
        if (!MainLoop.nextRAF) {
          MainLoop.nextRAF = now + 1000/60;
        } else {
          while (now + 2 >= MainLoop.nextRAF) { // fudge a little, to avoid timer jitter causing us to do lots of delay:0
            MainLoop.nextRAF += 1000/60;
          }
        }
        var delay = Math.max(MainLoop.nextRAF - now, 0);
        setTimeout(func, delay);
      },
  requestAnimationFrame(func) {
        if (globalThis.requestAnimationFrame) {
          requestAnimationFrame(func);
        } else {
          MainLoop.fakeRequestAnimationFrame(func);
        }
      },
  };
  var _emscripten_set_main_loop_timing = (mode, value) => {
      MainLoop.timingMode = mode;
      MainLoop.timingValue = value;
  
      if (!MainLoop.func) {
        return 1; // Return non-zero on failure, can't set timing mode when there is no main loop.
      }
  
      if (!MainLoop.running) {
        
        MainLoop.running = true;
      }
      if (mode == 0) {
        MainLoop.scheduler = function MainLoop_scheduler_setTimeout() {
          var timeUntilNextTick = Math.max(0, MainLoop.tickStartTime + value - _emscripten_get_now())|0;
          setTimeout(MainLoop.runner, timeUntilNextTick); // doing this each time means that on exception, we stop
        };
      } else if (mode == 1) {
        MainLoop.scheduler = function MainLoop_scheduler_rAF() {
          MainLoop.requestAnimationFrame(MainLoop.runner);
        };
      } else {
        if (!MainLoop.setImmediate) {
          if (globalThis.scheduler) {
            // Some modern browsers implement scheduler.postTask, but not all.
            MainLoop.setImmediate = scheduler.postTask.bind(scheduler);
          } else if (globalThis.setImmediate) {
            MainLoop.setImmediate = setImmediate;
          } else {
            // Emulate setImmediate. (note: not a complete polyfill, we don't emulate clearImmediate() to keep code size to minimum, since not needed)
            var setImmediates = [];
            var emscriptenMainLoopMessageId = 'setimmediate';
            /** @param {Event} event */
            var MainLoop_setImmediate_messageHandler = (event) => {
              if (event.data === emscriptenMainLoopMessageId) {
                event.stopPropagation();
                setImmediates.shift()();
              }
            };
            addEventListener('message', MainLoop_setImmediate_messageHandler, true);
            MainLoop.setImmediate = /** @type{function(function(): ?, ...?): number} */((func) => {
              setImmediates.push(func);
              if (ENVIRONMENT_IS_WORKER) {
                // The postMessge API in a Worker, sends message to the main
                // thread and does not support the `targetOrigin` (*) argument.
                postMessage(emscriptenMainLoopMessageId);
              } else {
                postMessage(emscriptenMainLoopMessageId, '*');
              }
            });
          }
        }
        MainLoop.scheduler = function MainLoop_scheduler_setImmediate() {
          MainLoop.setImmediate(MainLoop.runner);
        };
      }
      return 0;
    };
  
  var _eglSwapInterval = (display, interval) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      if (interval == 0) _emscripten_set_main_loop_timing(0, 0);
      else _emscripten_set_main_loop_timing(1, interval);
  
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1;
    };

  var _eglTerminate = (display) => {
      if (display != 62000) {
        EGL.setErrorCode(0x3008 /* EGL_BAD_DISPLAY */);
        return 0;
      }
      EGL.currentContext = 0;
      EGL.currentReadSurface = 0;
      EGL.currentDrawSurface = 0;
      EGL.defaultDisplayInitialized = false;
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1;
    };

  
  var _eglWaitClient = () => {
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1;
    };
  var _eglWaitGL = _eglWaitClient;

  var _eglWaitNative = (nativeEngineId) => {
      EGL.setErrorCode(0x3000 /* EGL_SUCCESS */);
      return 1;
    };

  var readEmAsmArgsArray = [];
  
  
  
  
  /** @type {!Float64Array} */
  var HEAPF64;
  
  var readEmAsmArgs = (sigPtr, buf) => {
      readEmAsmArgsArray.length = 0;
      var ch;
      // Most arguments are i32s, so shift the buffer pointer so it is a plain
      // index into HEAP32.
      while (ch = HEAPU8[sigPtr++]) {
        // Floats are always passed as doubles, so all types except for 'i'
        // are 8 bytes and require alignment.
        var wide = (ch != 105);
        wide &= (ch != 112);
        buf += wide && (buf % 8) ? 4 : 0;
        readEmAsmArgsArray.push(
          // Special case for pointers under wasm64 or CAN_ADDRESS_2GB mode.
          ch == 112 ? HEAPU32[((buf)>>2)] :
          ch == 106 ? HEAP64[((buf)>>3)] :
          ch == 105 ?
            HEAP32[((buf)>>2)] :
            HEAPF64[((buf)>>3)]
        );
        buf += wide ? 8 : 4;
      }
      return readEmAsmArgsArray;
    };
  var runEmAsmFunction = (code, sigPtr, argbuf) => {
      var args = readEmAsmArgs(sigPtr, argbuf);
      return ASM_CONSTS[code](...args);
    };
  var _emscripten_asm_const_int = (code, sigPtr, argbuf) => {
      return runEmAsmFunction(code, sigPtr, argbuf);
    };

  var runMainThreadEmAsm = (emAsmAddr, sigPtr, argbuf, sync) => {
      var args = readEmAsmArgs(sigPtr, argbuf);
      return ASM_CONSTS[emAsmAddr](...args);
    };
  var _emscripten_asm_const_int_sync_on_main_thread = (emAsmAddr, sigPtr, argbuf) => runMainThreadEmAsm(emAsmAddr, sigPtr, argbuf, 1);

  var _emscripten_asm_const_ptr_sync_on_main_thread = (emAsmAddr, sigPtr, argbuf) => runMainThreadEmAsm(emAsmAddr, sigPtr, argbuf, 1);

  var _emscripten_cancel_main_loop = () => {
      MainLoop.pause();
      MainLoop.func = null;
    };


  var onExits = [];
  var addOnExit = (cb) => onExits.push(cb);
  var JSEvents = {
  removeAllEventListeners() {
        while (JSEvents.eventHandlers.length) {
          JSEvents._removeHandler(JSEvents.eventHandlers.length - 1);
        }
        JSEvents.deferredCalls = [];
      },
  inEventHandler:0,
  deferredCalls:[],
  deferCall(targetFunction, precedence, argsList) {
        function arraysHaveEqualContent(arrA, arrB) {
          if (arrA.length != arrB.length) return false;
  
          for (var i = 0; i < arrA.length; i++) {
            if (arrA[i] != arrB[i]) return false;
          }
          return true;
        }
        // Test if the given call was already queued, and if so, don't add it again.
        for (var call of JSEvents.deferredCalls) {
          if (call.targetFunction == targetFunction && arraysHaveEqualContent(call.argsList, argsList)) {
            return;
          }
        }
        JSEvents.deferredCalls.push({
          targetFunction,
          precedence,
          argsList
        });
  
        JSEvents.deferredCalls.sort((x,y) => x.precedence - y.precedence);
      },
  removeDeferredCalls(targetFunction) {
        JSEvents.deferredCalls = JSEvents.deferredCalls.filter((call) => call.targetFunction != targetFunction);
      },
  canPerformEventHandlerRequests() {
        // Browsers that support navigator.userActivation.isActive: https://developer.mozilla.org/en-US/docs/Web/API/UserActivation/isActive
        if (navigator.userActivation) {
          // Verify against transient activation status from UserActivation API
          // whether it is possible to perform a request here without needing to defer. See
          // https://developer.mozilla.org/en-US/docs/Web/Security/User_activation#transient_activation
          // and https://caniuse.com/mdn-api_useractivation
          return navigator.userActivation.isActive;
        }
  
        return JSEvents.inEventHandler && JSEvents.currentEventHandler.allowsDeferredCalls;
      },
  runDeferredCalls() {
        if (!JSEvents.canPerformEventHandlerRequests()) {
          return;
        }
        var deferredCalls = JSEvents.deferredCalls;
        JSEvents.deferredCalls = [];
        for (var call of deferredCalls) {
          call.targetFunction(...call.argsList);
        }
      },
  eventHandlers:[],
  removeAllHandlersOnTarget:(target, eventTypeString) => {
        for (var i = 0; i < JSEvents.eventHandlers.length; ++i) {
          if (JSEvents.eventHandlers[i].target == target &&
            (!eventTypeString || eventTypeString == JSEvents.eventHandlers[i].eventTypeString)) {
             JSEvents._removeHandler(i--);
           }
        }
      },
  _removeHandler(i) {
        var h = JSEvents.eventHandlers[i];
        h.target.removeEventListener(h.eventTypeString, h.eventListenerFunc, h.useCapture);
        JSEvents.eventHandlers.splice(i, 1);
      },
  registerOrRemoveHandler(eventHandler) {
        if (!eventHandler.target) {
          return -4;
        }
        if (eventHandler.callbackfunc) {
          eventHandler.eventListenerFunc = function(event) {
            // Increment nesting count for the event handler.
            ++JSEvents.inEventHandler;
            JSEvents.currentEventHandler = eventHandler;
            // Process any old deferred calls the user has placed.
            JSEvents.runDeferredCalls();
            // Process the actual event, calls back to user C code handler.
            eventHandler.handlerFunc(event);
            // Process any new deferred calls that were placed right now from this event handler.
            JSEvents.runDeferredCalls();
            // Out of event handler - restore nesting count.
            --JSEvents.inEventHandler;
          };
  
          eventHandler.target.addEventListener(eventHandler.eventTypeString,
                                               eventHandler.eventListenerFunc,
                                               eventHandler.useCapture);
          JSEvents.eventHandlers.push(eventHandler);
        } else {
          for (var i = 0; i < JSEvents.eventHandlers.length; ++i) {
            if (JSEvents.eventHandlers[i].target == eventHandler.target
             && JSEvents.eventHandlers[i].eventTypeString == eventHandler.eventTypeString) {
               JSEvents._removeHandler(i--);
             }
          }
        }
        return 0;
      },
  removeSingleHandler(eventHandler) {
        let success = false;
        for (let i = 0; i < JSEvents.eventHandlers.length; ++i) {
          const handler = JSEvents.eventHandlers[i];
          if (handler.target === eventHandler.target
            && handler.eventTypeId === eventHandler.eventTypeId
            && handler.callbackfunc === eventHandler.callbackfunc
            && handler.userData === eventHandler.userData) {
            // in some very rare cases (ex: Safari / fullscreen events), there is more than 1 handler (eventTypeString is different)
            JSEvents._removeHandler(i--);
            success = true;
          }
        }
        return success ? 0 : -5;
      },
  getNodeNameForTarget(target) {
        if (target == window) return '#window';
        if (target == screen) return '#screen';
        return target?.nodeName ?? '';
      },
  fullscreenEnabled() {
        return document.fullscreenEnabled
        // Safari 13.0.3 on macOS Catalina 10.15.1 still ships with prefixed webkitFullscreenEnabled.
        // TODO: If Safari at some point ships with unprefixed version, update the version check above.
        ?? document.webkitFullscreenEnabled
         ;
      },
  };
  
  /** @type {Object} */
  var specialHTMLTargets = [0, globalThis.document ?? 0, globalThis.window ?? 0];
  
  
  var maybeCStringToJsString = (cString) => {
      // 'cString > 2' checks if the input is a number, and isn't of the special
      // values we accept here, EMSCRIPTEN_EVENT_TARGET_* (which map to 0, 1, 2).
      // In other words, if cString > 2 then it's a pointer to a valid place in
      // memory, and points to a C string.
      return cString > 2 ? UTF8ToString(cString) : cString;
    };
  
  var findEventTarget = (target) => {
      target = maybeCStringToJsString(target);
      var domElement = specialHTMLTargets[target] || globalThis.document?.querySelector(target);
      return domElement;
    };
  var findCanvasEventTarget = findEventTarget;
  
  var _emscripten_get_canvas_element_size = (target, width, height) => {
      var canvas = findCanvasEventTarget(target);
      if (!canvas) return -4;
      HEAP32[((width)>>2)] = canvas.width;
      HEAP32[((height)>>2)] = canvas.height;
    };
  
  
  
  
  
  var stackAlloc = (sz) => __emscripten_stack_alloc(sz);
  var stringToUTF8OnStack = (str) => {
      var size = lengthBytesUTF8(str) + 1;
      var ret = stackAlloc(size);
      stringToUTF8(str, ret, size);
      return ret;
    };
  
  var getCanvasElementSize = (target) => {
      var sp = stackSave();
      var w = stackAlloc(8);
      var h = w + 4;
  
      var targetInt = stringToUTF8OnStack(target.id);
      var ret = _emscripten_get_canvas_element_size(targetInt, w, h);
      var size = [HEAP32[((w)>>2)], HEAP32[((h)>>2)]];
      stackRestore(sp);
      return size;
    };
  
  var _emscripten_set_canvas_element_size = (target, width, height) => {
      var canvas = findCanvasEventTarget(target);
      if (!canvas) return -4;
      canvas.width = width;
      canvas.height = height;
      return 0;
    };
  
  
  
  var setCanvasElementSize = (target, width, height) => {
      if (!target.controlTransferredOffscreen) {
        target.width = width;
        target.height = height;
      } else {
        // This function is being called from high-level JavaScript code instead of asm.js/Wasm,
        // and it needs to synchronously proxy over to another thread, so marshal the string onto the heap to do the call.
        var sp = stackSave();
        var targetInt = stringToUTF8OnStack(target.id);
        _emscripten_set_canvas_element_size(targetInt, width, height);
        stackRestore(sp);
      }
    };
  
  var currentFullscreenStrategy = 0;
  
  var callCanvasResizedCallback = (strategy) => {
      if (strategy.canvasResizedCallback) {
        ((a1, a2, a3) => dynCall_iiii(strategy.canvasResizedCallback, a1, a2, a3))(37, 0, strategy.canvasResizedCallbackUserData);
      }
    };
  var registerRestoreOldStyle = (canvas) => {
      var canvasSize = getCanvasElementSize(canvas);
      var oldWidth = canvasSize[0];
      var oldHeight = canvasSize[1];
      var oldCssWidth = canvas.style.width;
      var oldCssHeight = canvas.style.height;
      var oldBackgroundColor = canvas.style.backgroundColor; // Chrome reads color from here.
      var oldDocumentBackgroundColor = document.body.style.backgroundColor; // IE11 reads color from here.
      // Firefox always has black background color.
      var oldPaddingLeft = canvas.style.paddingLeft; // Chrome, FF, Safari
      var oldPaddingRight = canvas.style.paddingRight;
      var oldPaddingTop = canvas.style.paddingTop;
      var oldPaddingBottom = canvas.style.paddingBottom;
      var oldMarginLeft = canvas.style.marginLeft; // IE11
      var oldMarginRight = canvas.style.marginRight;
      var oldMarginTop = canvas.style.marginTop;
      var oldMarginBottom = canvas.style.marginBottom;
      var oldDocumentBodyMargin = document.body.style.margin;
      var oldDocumentOverflow = document.documentElement.style.overflow; // Chrome, Firefox
      var oldDocumentScroll = document.body.scroll; // IE
      var oldImageRendering = canvas.style.imageRendering;
  
      function restoreOldStyle() {
        if (!getFullscreenElement()) {
          document.removeEventListener('fullscreenchange', restoreOldStyle);
  
          document.removeEventListener('webkitfullscreenchange', restoreOldStyle);
  
          setCanvasElementSize(canvas, oldWidth, oldHeight);
  
          canvas.style.width = oldCssWidth;
          canvas.style.height = oldCssHeight;
          canvas.style.backgroundColor = oldBackgroundColor; // Chrome
          // IE11 hack: assigning 'undefined' or an empty string to document.body.style.backgroundColor has no effect, so first assign back the default color
          // before setting the undefined value. Setting undefined value is also important, or otherwise we would later treat that as something that the user
          // had explicitly set so subsequent fullscreen transitions would not set background color properly.
          if (!oldDocumentBackgroundColor) document.body.style.backgroundColor = 'white';
          document.body.style.backgroundColor = oldDocumentBackgroundColor; // IE11
          canvas.style.paddingLeft = oldPaddingLeft; // Chrome, FF, Safari
          canvas.style.paddingRight = oldPaddingRight;
          canvas.style.paddingTop = oldPaddingTop;
          canvas.style.paddingBottom = oldPaddingBottom;
          canvas.style.marginLeft = oldMarginLeft; // IE11
          canvas.style.marginRight = oldMarginRight;
          canvas.style.marginTop = oldMarginTop;
          canvas.style.marginBottom = oldMarginBottom;
          document.body.style.margin = oldDocumentBodyMargin;
          document.documentElement.style.overflow = oldDocumentOverflow; // Chrome, Firefox
          document.body.scroll = oldDocumentScroll; // IE
          canvas.style.imageRendering = oldImageRendering;
          if (canvas.GLctxObject) canvas.GLctxObject.GLctx.viewport(0, 0, oldWidth, oldHeight);
  
          callCanvasResizedCallback(currentFullscreenStrategy);
        }
      }
      document.addEventListener('fullscreenchange', restoreOldStyle);
      document.addEventListener('webkitfullscreenchange', restoreOldStyle);
      return restoreOldStyle;
    };
  
  
  var setLetterbox = (element, topBottom, leftRight) => {
      // Cannot use margin to specify letterboxes in FF or Chrome, since those ignore margins in fullscreen mode.
      element.style.paddingLeft = element.style.paddingRight = leftRight + 'px';
      element.style.paddingTop = element.style.paddingBottom = topBottom + 'px';
    };
  
  
  var getBoundingClientRect = (e) => specialHTMLTargets.indexOf(e) < 0 ? e.getBoundingClientRect() : {'left':0,'top':0};
  var JSEvents_resizeCanvasForFullscreen = (target, strategy) => {
      var restoreOldStyle = registerRestoreOldStyle(target);
      var cssWidth = strategy.softFullscreen ? innerWidth : screen.width;
      var cssHeight = strategy.softFullscreen ? innerHeight : screen.height;
      var rect = getBoundingClientRect(target);
      var windowedCssWidth = rect.width;
      var windowedCssHeight = rect.height;
      var canvasSize = getCanvasElementSize(target);
      var windowedRttWidth = canvasSize[0];
      var windowedRttHeight = canvasSize[1];
  
      if (strategy.scaleMode == 3) {
        setLetterbox(target, (cssHeight - windowedCssHeight) / 2, (cssWidth - windowedCssWidth) / 2);
        cssWidth = windowedCssWidth;
        cssHeight = windowedCssHeight;
      } else if (strategy.scaleMode == 2) {
        if (cssWidth*windowedRttHeight < windowedRttWidth*cssHeight) {
          var desiredCssHeight = windowedRttHeight * cssWidth / windowedRttWidth;
          setLetterbox(target, (cssHeight - desiredCssHeight) / 2, 0);
          cssHeight = desiredCssHeight;
        } else {
          var desiredCssWidth = windowedRttWidth * cssHeight / windowedRttHeight;
          setLetterbox(target, 0, (cssWidth - desiredCssWidth) / 2);
          cssWidth = desiredCssWidth;
        }
      }
  
      // If we are adding padding, must choose a background color or otherwise Chrome will give the
      // padding a default white color. Do it only if user has not customized their own background color.
      target.style.backgroundColor ||= 'black';
      // IE11 does the same, but requires the color to be set in the document body.
      document.body.style.backgroundColor ||= 'black'; // IE11
      // Firefox always shows black letterboxes independent of style color.
  
      target.style.width = cssWidth + 'px';
      target.style.height = cssHeight + 'px';
  
      if (strategy.filteringMode == 1) {
        target.style.imageRendering = 'optimizeSpeed';
        target.style.imageRendering = '-moz-crisp-edges';
        target.style.imageRendering = '-o-crisp-edges';
        target.style.imageRendering = '-webkit-optimize-contrast';
        target.style.imageRendering = 'optimize-contrast';
        target.style.imageRendering = 'crisp-edges';
        target.style.imageRendering = 'pixelated';
      }
  
      var dpiScale = (strategy.canvasResolutionScaleMode == 2) ? devicePixelRatio : 1;
      if (strategy.canvasResolutionScaleMode != 0) {
        var newWidth = (cssWidth * dpiScale)|0;
        var newHeight = (cssHeight * dpiScale)|0;
        setCanvasElementSize(target, newWidth, newHeight);
        if (target.GLctxObject) target.GLctxObject.GLctx.viewport(0, 0, newWidth, newHeight);
      }
      return restoreOldStyle;
    };
  
  var JSEvents_requestFullscreen = (target, strategy) => {
      // EMSCRIPTEN_FULLSCREEN_SCALE_DEFAULT + EMSCRIPTEN_FULLSCREEN_CANVAS_SCALE_NONE is a mode where no extra logic is performed to the DOM elements.
      if (strategy.scaleMode != 0 || strategy.canvasResolutionScaleMode != 0) {
        JSEvents_resizeCanvasForFullscreen(target, strategy);
      }
  
      if (target.requestFullscreen) {
        target.requestFullscreen();
      } else if (target.webkitRequestFullscreen) {
        // Safari didn't Element.requestFullscreen support until 16.4
        // See: https://developer.mozilla.org/en-US/docs/Web/API/Element/requestFullscreen
        target.webkitRequestFullscreen(Element.ALLOW_KEYBOARD_INPUT);
      } else {
        return JSEvents.fullscreenEnabled() ? -3 : -1;
      }
  
      currentFullscreenStrategy = strategy;
      callCanvasResizedCallback(strategy);
      return 0;
    };
  var _emscripten_exit_fullscreen = () => {
      if (!JSEvents.fullscreenEnabled()) return -1;
      // Make sure no queued up calls will fire after this.
      JSEvents.removeDeferredCalls(JSEvents_requestFullscreen);
  
      var d = specialHTMLTargets[1];
      if (d.exitFullscreen) {
        d.fullscreenElement && d.exitFullscreen();
      } else if (d.webkitExitFullscreen) {
        d.webkitFullscreenElement && d.webkitExitFullscreen();
      } else {
        return -1;
      }
  
      return 0;
    };

  
  var requestPointerLock = (target) => {
      if (target.requestPointerLock) {
        target.requestPointerLock();
      } else {
        // document.body is known to accept pointer lock, so use that to differentiate if the user passed a bad element,
        // or if the whole browser just doesn't support the feature.
        if (document.body.requestPointerLock) {
          return -3;
        }
        return -1;
      }
      return 0;
    };
  var _emscripten_exit_pointerlock = () => {
      // Make sure no queued up calls will fire after this.
      JSEvents.removeDeferredCalls(requestPointerLock);
      if (!document.exitPointerLock) return -1;
      document.exitPointerLock();
      return 0;
    };

  
  var _emscripten_force_exit = (status) => {
      __emscripten_runtime_keepalive_clear();
      _exit(status);
    };

  var _emscripten_get_device_pixel_ratio = () => {
      return globalThis.devicePixelRatio ?? 1.0;
    };

  
  
  var _emscripten_get_element_css_size = (target, width, height) => {
      target = findEventTarget(target);
      if (!target) return -4;
  
      var rect = getBoundingClientRect(target);
      HEAPF64[((width)>>3)] = rect.width;
      HEAPF64[((height)>>3)] = rect.height;
  
      return 0;
    };

  
  
  
  
  var fillGamepadEventData = (eventStruct, e) => {
      HEAPF64[((eventStruct)>>3)] = e.timestamp;
      for (var i = 0; i < e.axes.length; ++i) {
        HEAPF64[(((eventStruct+i*8)+(16))>>3)] = e.axes[i];
      }
      for (var i = 0; i < e.buttons.length; ++i) {
        HEAP8[(eventStruct+i)+(1040)] = e.buttons[i].pressed;
        HEAPF64[(((eventStruct+i*8)+(528))>>3)] = e.buttons[i].value;
      }
      HEAP8[(eventStruct)+(1104)] = e.connected;
      HEAP32[(((eventStruct)+(1108))>>2)] = e.index;
      HEAP32[(((eventStruct)+(8))>>2)] = e.axes.length;
      HEAP32[(((eventStruct)+(12))>>2)] = e.buttons.length;
      stringToUTF8(e.id, eventStruct + 1112, 64);
      stringToUTF8(e.mapping, eventStruct + 1176, 64);
    };
  var _emscripten_get_gamepad_status = (index, gamepadState) => {
      // INVALID_PARAM is returned on a Gamepad index that never was there.
      if (index < 0 || index >= JSEvents.lastGamepadState.length) return -5;
  
      // NO_DATA is returned on a Gamepad index that was removed.
      // For previously disconnected gamepads there should be an empty slot (null/undefined/false) at the index.
      // This is because gamepads must keep their original position in the array.
      // For example, removing the first of two gamepads produces [null/undefined/false, gamepad].
      if (!JSEvents.lastGamepadState[index]) return -7;
  
      fillGamepadEventData(gamepadState, JSEvents.lastGamepadState[index]);
      return 0;
    };


  var _emscripten_get_num_gamepads = () => {
      // N.B. Do not call emscripten_get_num_gamepads() unless having first called emscripten_sample_gamepad_data(), and that has returned EMSCRIPTEN_RESULT_SUCCESS.
      // Otherwise the following line will throw an exception.
      return JSEvents.lastGamepadState.length;
    };

  
  var _emscripten_get_screen_size = (width, height) => {
      HEAP32[((width)>>2)] = screen.width;
      HEAP32[((height)>>2)] = screen.height;
    };

  var _emscripten_glActiveTexture = (x0) => GLctx.activeTexture(x0);

  var _emscripten_glAttachShader = (program, shader) => {
      GLctx.attachShader(GL.programs[program], GL.shaders[shader]);
    };

  var _emscripten_glBeginQueryEXT = (target, id) => {
      GLctx.disjointTimerQueryExt['beginQueryEXT'](target, GL.queries[id]);
    };

  
  var _emscripten_glBindAttribLocation = (program, index, name) => {
      GLctx.bindAttribLocation(GL.programs[program], index, UTF8ToString(name));
    };

  var _emscripten_glBindBuffer = (target, buffer) => {
  
      GLctx.bindBuffer(target, GL.buffers[buffer]);
    };

  var _emscripten_glBindFramebuffer = (target, framebuffer) => {
  
      GLctx.bindFramebuffer(target, GL.framebuffers[framebuffer]);
  
    };

  var _emscripten_glBindRenderbuffer = (target, renderbuffer) => {
      GLctx.bindRenderbuffer(target, GL.renderbuffers[renderbuffer]);
    };

  var _emscripten_glBindTexture = (target, texture) => {
      GLctx.bindTexture(target, GL.textures[texture]);
    };

  
  var _emscripten_glBindVertexArray = (vao) => {
      GLctx.bindVertexArray(GL.vaos[vao]);
    };
  var _glBindVertexArray = _emscripten_glBindVertexArray;
  var _emscripten_glBindVertexArrayOES = _glBindVertexArray;

  var _emscripten_glBlendColor = (x0, x1, x2, x3) => GLctx.blendColor(x0, x1, x2, x3);

  var _emscripten_glBlendEquation = (x0) => GLctx.blendEquation(x0);

  var _emscripten_glBlendEquationSeparate = (x0, x1) => GLctx.blendEquationSeparate(x0, x1);

  var _emscripten_glBlendFunc = (x0, x1) => GLctx.blendFunc(x0, x1);

  var _emscripten_glBlendFuncSeparate = (x0, x1, x2, x3) => GLctx.blendFuncSeparate(x0, x1, x2, x3);

  
  var _emscripten_glBufferData = (target, size, data, usage) => {
  
      // N.b. here first form specifies a heap subarray, second form an integer
      // size, so the ?: code here is polymorphic. It is advised to avoid
      // randomly mixing both uses in calling code, to avoid any potential JS
      // engine JIT issues.
      GLctx.bufferData(target, data ? HEAPU8.subarray(data, data+size) : size, usage);
    };

  
  var webglBufferSubData = (target, offset, size, data, src = HEAPU8) => {
      GLctx.bufferSubData(target, offset, src.subarray(data, data + size));
    };
  
  var _emscripten_glBufferSubData = (target, offset, size, data) => webglBufferSubData(target, offset, size, data);

  var _emscripten_glCheckFramebufferStatus = (x0) => GLctx.checkFramebufferStatus(x0);

  var _emscripten_glClear = (x0) => GLctx.clear(x0);

  var _emscripten_glClearColor = (x0, x1, x2, x3) => GLctx.clearColor(x0, x1, x2, x3);

  var _emscripten_glClearDepthf = (x0) => GLctx.clearDepth(x0);

  var _emscripten_glClearStencil = (x0) => GLctx.clearStencil(x0);

  var _emscripten_glClipControlEXT = (origin, depth) => {
      GLctx.extClipControl['clipControlEXT'](origin, depth);
    };

  var _emscripten_glColorMask = (red, green, blue, alpha) => {
      GLctx.colorMask(!!red, !!green, !!blue, !!alpha);
    };

  var _emscripten_glCompileShader = (shader) => {
      GLctx.compileShader(GL.shaders[shader]);
    };

  
  var _emscripten_glCompressedTexImage2D = (target, level, internalFormat, width, height, border, imageSize, data) => {
      // `data` may be null here, which means "allocate uninitialized space but
      // don't upload" in GLES parlance, but `compressedTexImage2D` requires the
      // final data parameter, so we simply pass a heap view starting at zero
      // effectively uploading whatever happens to be near address zero.  See
      // https://github.com/emscripten-core/emscripten/issues/19300.
      GLctx.compressedTexImage2D(target, level, internalFormat, width, height, border, HEAPU8.subarray(data, data + imageSize));
    };

  
  var _emscripten_glCompressedTexSubImage2D = (target, level, xoffset, yoffset, width, height, format, imageSize, data) => {
      GLctx.compressedTexSubImage2D(target, level, xoffset, yoffset, width, height, format, HEAPU8.subarray(data, data + imageSize));
    };

  var _emscripten_glCopyTexImage2D = (x0, x1, x2, x3, x4, x5, x6, x7) => GLctx.copyTexImage2D(x0, x1, x2, x3, x4, x5, x6, x7);

  var _emscripten_glCopyTexSubImage2D = (x0, x1, x2, x3, x4, x5, x6, x7) => GLctx.copyTexSubImage2D(x0, x1, x2, x3, x4, x5, x6, x7);

  var _emscripten_glCreateProgram = () => {
      var id = GL.getNewId(GL.programs);
      var program = GLctx.createProgram();
      // Store additional information needed for each shader program:
      program.name = id;
      // Lazy cache results of
      // glGetProgramiv(GL_ACTIVE_UNIFORM_MAX_LENGTH/GL_ACTIVE_ATTRIBUTE_MAX_LENGTH/GL_ACTIVE_UNIFORM_BLOCK_MAX_NAME_LENGTH)
      program.maxUniformLength = program.maxAttributeLength = program.maxUniformBlockNameLength = 0;
      program.uniformIdCounter = 1;
      GL.programs[id] = program;
      return id;
    };

  var _emscripten_glCreateShader = (shaderType) => {
      var id = GL.getNewId(GL.shaders);
      GL.shaders[id] = GLctx.createShader(shaderType);
  
      return id;
    };

  var _emscripten_glCullFace = (x0) => GLctx.cullFace(x0);

  
  var _emscripten_glDeleteBuffers = (n, buffers) => {
      for (var i = 0; i < n; i++) {
        var id = HEAP32[(((buffers)+(i*4))>>2)];
        var buffer = GL.buffers[id];
  
        // From spec: "glDeleteBuffers silently ignores 0's and names that do not
        // correspond to existing buffer objects."
        if (!buffer) continue;
  
        GLctx.deleteBuffer(buffer);
        buffer.name = 0;
        GL.buffers[id] = null;
  
      }
    };

  
  var _emscripten_glDeleteFramebuffers = (n, framebuffers) => {
      for (var i = 0; i < n; ++i) {
        var id = HEAP32[(((framebuffers)+(i*4))>>2)];
        var framebuffer = GL.framebuffers[id];
        if (!framebuffer) continue; // GL spec: "glDeleteFramebuffers silently ignores 0s and names that do not correspond to existing framebuffer objects".
        GLctx.deleteFramebuffer(framebuffer);
        framebuffer.name = 0;
        GL.framebuffers[id] = null;
      }
    };

  var _emscripten_glDeleteProgram = (id) => {
      if (!id) return;
      var program = GL.programs[id];
      if (!program) {
        // glDeleteProgram actually signals an error when deleting a nonexisting
        // object, unlike some other GL delete functions.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      GLctx.deleteProgram(program);
      program.name = 0;
      GL.programs[id] = null;
    };

  
  var _emscripten_glDeleteQueriesEXT = (n, ids) => {
      for (var i = 0; i < n; i++) {
        var id = HEAP32[(((ids)+(i*4))>>2)];
        var query = GL.queries[id];
        if (!query) continue; // GL spec: "unused names in ids are ignored, as is the name zero."
        GLctx.disjointTimerQueryExt['deleteQueryEXT'](query);
        GL.queries[id] = null;
      }
    };

  
  var _emscripten_glDeleteRenderbuffers = (n, renderbuffers) => {
      for (var i = 0; i < n; i++) {
        var id = HEAP32[(((renderbuffers)+(i*4))>>2)];
        var renderbuffer = GL.renderbuffers[id];
        if (!renderbuffer) continue; // GL spec: "glDeleteRenderbuffers silently ignores 0s and names that do not correspond to existing renderbuffer objects".
        GLctx.deleteRenderbuffer(renderbuffer);
        renderbuffer.name = 0;
        GL.renderbuffers[id] = null;
      }
    };

  var _emscripten_glDeleteShader = (id) => {
      if (!id) return;
      var shader = GL.shaders[id];
      if (!shader) {
        // glDeleteShader actually signals an error when deleting a nonexisting
        // object, unlike some other GL delete functions.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      GLctx.deleteShader(shader);
      GL.shaders[id] = null;
    };

  
  var _emscripten_glDeleteTextures = (n, textures) => {
      for (var i = 0; i < n; i++) {
        var id = HEAP32[(((textures)+(i*4))>>2)];
        var texture = GL.textures[id];
        // GL spec: "glDeleteTextures silently ignores 0s and names that do not
        // correspond to existing textures".
        if (!texture) continue;
        GLctx.deleteTexture(texture);
        texture.name = 0;
        GL.textures[id] = null;
      }
    };

  
  
  var _emscripten_glDeleteVertexArrays = (n, vaos) => {
      for (var i = 0; i < n; i++) {
        var id = HEAP32[(((vaos)+(i*4))>>2)];
        GLctx.deleteVertexArray(GL.vaos[id]);
        GL.vaos[id] = null;
      }
    };
  var _glDeleteVertexArrays = _emscripten_glDeleteVertexArrays;
  var _emscripten_glDeleteVertexArraysOES = _glDeleteVertexArrays;

  var _emscripten_glDepthFunc = (x0) => GLctx.depthFunc(x0);

  var _emscripten_glDepthMask = (flag) => {
      GLctx.depthMask(!!flag);
    };

  var _emscripten_glDepthRangef = (x0, x1) => GLctx.depthRange(x0, x1);

  var _emscripten_glDetachShader = (program, shader) => {
      GLctx.detachShader(GL.programs[program], GL.shaders[shader]);
    };

  var _emscripten_glDisable = (x0) => GLctx.disable(x0);

  var _emscripten_glDisableVertexAttribArray = (index) => {
      GLctx.disableVertexAttribArray(index);
    };

  var _emscripten_glDrawArrays = (mode, first, count) => {
  
      GLctx.drawArrays(mode, first, count);
  
    };

  
  var _emscripten_glDrawArraysInstanced = (mode, first, count, primcount) => {
      GLctx.drawArraysInstanced(mode, first, count, primcount);
    };
  var _glDrawArraysInstanced = _emscripten_glDrawArraysInstanced;
  var _emscripten_glDrawArraysInstancedANGLE = _glDrawArraysInstanced;

  
  var tempFixedLengthArray = [];
  
  
  var _emscripten_glDrawBuffers = (n, bufs) => {
  
      var bufArray = tempFixedLengthArray[n];
      for (var i = 0; i < n; i++) {
        bufArray[i] = HEAP32[(((bufs)+(i*4))>>2)];
      }
  
      GLctx.drawBuffers(bufArray);
    };
  var _glDrawBuffers = _emscripten_glDrawBuffers;
  var _emscripten_glDrawBuffersWEBGL = _glDrawBuffers;

  
  var _emscripten_glDrawElements = (mode, count, type, indices) => {
  
      GLctx.drawElements(mode, count, type, indices);
  
    };

  
  var _emscripten_glDrawElementsInstanced = (mode, count, type, indices, primcount) => {
      GLctx.drawElementsInstanced(mode, count, type, indices, primcount);
    };
  var _glDrawElementsInstanced = _emscripten_glDrawElementsInstanced;
  var _emscripten_glDrawElementsInstancedANGLE = _glDrawElementsInstanced;

  var _emscripten_glEnable = (x0) => GLctx.enable(x0);

  var _emscripten_glEnableVertexAttribArray = (index) => {
      GLctx.enableVertexAttribArray(index);
    };

  var _emscripten_glEndQueryEXT = (target) => {
      GLctx.disjointTimerQueryExt['endQueryEXT'](target);
    };

  var _emscripten_glFinish = () => GLctx.finish();

  var _emscripten_glFlush = () => GLctx.flush();

  var _emscripten_glFramebufferRenderbuffer = (target, attachment, renderbuffertarget, renderbuffer) => {
      GLctx.framebufferRenderbuffer(target, attachment, renderbuffertarget,
                                         GL.renderbuffers[renderbuffer]);
    };

  var _emscripten_glFramebufferTexture2D = (target, attachment, textarget, texture, level) => {
      GLctx.framebufferTexture2D(target, attachment, textarget,
                                      GL.textures[texture], level);
    };

  var _emscripten_glFrontFace = (x0) => GLctx.frontFace(x0);

  var _emscripten_glGenBuffers = (n, buffers) => {
      GL.genObject(n, buffers, 'createBuffer', GL.buffers
        );
    };

  var _emscripten_glGenFramebuffers = (n, ids) => {
      GL.genObject(n, ids, 'createFramebuffer', GL.framebuffers
        );
    };

  
  var _emscripten_glGenQueriesEXT = (n, ids) => {
      for (var i = 0; i < n; i++) {
        var query = GLctx.disjointTimerQueryExt['createQueryEXT']();
        if (!query) {
          GL.recordError(0x502 /* GL_INVALID_OPERATION */);
          while (i < n) HEAP32[(((ids)+(i++*4))>>2)] = 0;
          return;
        }
        var id = GL.getNewId(GL.queries);
        query.name = id;
        GL.queries[id] = query;
        HEAP32[(((ids)+(i*4))>>2)] = id;
      }
    };

  var _emscripten_glGenRenderbuffers = (n, renderbuffers) => {
      GL.genObject(n, renderbuffers, 'createRenderbuffer', GL.renderbuffers
        );
    };

  var _emscripten_glGenTextures = (n, textures) => {
      GL.genObject(n, textures, 'createTexture', GL.textures
        );
    };

  
  var _emscripten_glGenVertexArrays = (n, arrays) => {
      GL.genObject(n, arrays, 'createVertexArray', GL.vaos
        );
    };
  var _glGenVertexArrays = _emscripten_glGenVertexArrays;
  var _emscripten_glGenVertexArraysOES = _glGenVertexArrays;

  var _emscripten_glGenerateMipmap = (x0) => GLctx.generateMipmap(x0);

  
  
  var __glGetActiveAttribOrUniform = (funcName, program, index, bufSize, length, size, type, name) => {
      program = GL.programs[program];
      var info = GLctx[funcName](program, index);
      if (info) {
        // If an error occurs, nothing will be written to length, size and type and name.
        var numBytesWrittenExclNull = name && stringToUTF8(info.name, name, bufSize);
        if (length) HEAP32[((length)>>2)] = numBytesWrittenExclNull;
        if (size) HEAP32[((size)>>2)] = info.size;
        if (type) HEAP32[((type)>>2)] = info.type;
      }
    };
  
  var _emscripten_glGetActiveAttrib = (program, index, bufSize, length, size, type, name) =>
      __glGetActiveAttribOrUniform('getActiveAttrib', program, index, bufSize, length, size, type, name);

  
  var _emscripten_glGetActiveUniform = (program, index, bufSize, length, size, type, name) =>
      __glGetActiveAttribOrUniform('getActiveUniform', program, index, bufSize, length, size, type, name);

  
  var _emscripten_glGetAttachedShaders = (program, maxCount, count, shaders) => {
      var result = GLctx.getAttachedShaders(GL.programs[program]);
      var len = result.length;
      if (len > maxCount) {
        len = maxCount;
      }
      HEAP32[((count)>>2)] = len;
      for (var i = 0; i < len; ++i) {
        var id = GL.shaders.indexOf(result[i]);
        HEAP32[(((shaders)+(i*4))>>2)] = id;
      }
    };

  
  var _emscripten_glGetAttribLocation = (program, name) =>
      GLctx.getAttribLocation(GL.programs[program], UTF8ToString(name));

  var writeI53ToI64 = (ptr, num) => {
      HEAPU32[((ptr)>>2)] = num;
      var lower = HEAPU32[((ptr)>>2)];
      HEAPU32[(((ptr)+(4))>>2)] = (num - lower)/4294967296;
    };
  
  
  
  
  /** @type {!Float32Array} */
  var HEAPF32;
  var emscriptenWebGLGet = (name_, p, type) => {
      // Guard against user passing a null pointer.
      // Note that GLES2 spec does not say anything about how passing a null
      // pointer should be treated.  Testing on desktop core GL 3, the application
      // crashes on glGetIntegerv to a null pointer, but better to report an error
      // instead of doing anything random.
      if (!p) {
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      var ret = undefined;
      switch (name_) { // Handle a few trivial GLES values
        case 0x8DFA: // GL_SHADER_COMPILER
          ret = 1;
          break;
        case 0x8DF8: // GL_SHADER_BINARY_FORMATS
          if (type != 0 && type != 1) {
            GL.recordError(0x500); // GL_INVALID_ENUM
          }
          // Do not write anything to the out pointer, since no binary formats are
          // supported.
          return;
        case 0x8DF9: // GL_NUM_SHADER_BINARY_FORMATS
          ret = 0;
          break;
        case 0x86A2: // GL_NUM_COMPRESSED_TEXTURE_FORMATS
          // WebGL doesn't have GL_NUM_COMPRESSED_TEXTURE_FORMATS (it's obsolete
          // since GL_COMPRESSED_TEXTURE_FORMATS returns a JS array that can be
          // queried for length), so implement it ourselves to allow C++ GLES2
          // code to get the length.
          var formats = GLctx.getParameter(0x86A3 /*GL_COMPRESSED_TEXTURE_FORMATS*/);
          ret = formats ? formats.length : 0;
          break;
  
      }
  
      if (ret === undefined) {
        var result = GLctx.getParameter(name_);
        switch (typeof result) {
          case 'number':
            ret = result;
            break;
          case 'boolean':
            ret = result ? 1 : 0;
            break;
          case 'string':
            GL.recordError(0x500); // GL_INVALID_ENUM
            return;
          case 'object':
            if (result === null) {
              // null is a valid result for some (e.g., which buffer is bound -
              // perhaps nothing is bound), but otherwise can mean an invalid
              // name_, which we need to report as an error
              switch (name_) {
                case 0x8894: // ARRAY_BUFFER_BINDING
                case 0x8B8D: // CURRENT_PROGRAM
                case 0x8895: // ELEMENT_ARRAY_BUFFER_BINDING
                case 0x8CA6: // FRAMEBUFFER_BINDING or DRAW_FRAMEBUFFER_BINDING
                case 0x8CA7: // RENDERBUFFER_BINDING
                case 0x8069: // TEXTURE_BINDING_2D
                case 0x85B5: // WebGL 2 GL_VERTEX_ARRAY_BINDING, or WebGL 1 extension OES_vertex_array_object GL_VERTEX_ARRAY_BINDING_OES
                case 0x8514: { // TEXTURE_BINDING_CUBE_MAP
                  ret = 0;
                  break;
                }
                default: {
                  GL.recordError(0x500); // GL_INVALID_ENUM
                  return;
                }
              }
            } else if (result instanceof Float32Array ||
                       result instanceof Uint32Array ||
                       result instanceof Int32Array ||
                       result instanceof Array) {
              for (var i = 0; i < result.length; ++i) {
                switch (type) {
                  case 0: HEAP32[(((p)+(i*4))>>2)] = result[i]; break;
                  case 2: HEAPF32[(((p)+(i*4))>>2)] = result[i]; break;
                  case 4: HEAP8[(p)+(i)] = result[i] ? 1 : 0; break;
                }
              }
              return;
            } else {
              try {
                ret = result.name | 0;
              } catch(e) {
                GL.recordError(0x500); // GL_INVALID_ENUM
                err(`GL_INVALID_ENUM in glGet${type}v: Unknown object returned from WebGL getParameter(${name_})! (error: ${e})`);
                return;
              }
            }
            break;
          default:
            GL.recordError(0x500); // GL_INVALID_ENUM
            err(`GL_INVALID_ENUM in glGet${type}v: Native code calling glGet${type}v(${name_}) and it returns ${result} of type ${typeof(result)}!`);
            return;
        }
      }
  
      switch (type) {
        case 1: writeI53ToI64(p, ret); break;
        case 0: HEAP32[((p)>>2)] = ret; break;
        case 2:   HEAPF32[((p)>>2)] = ret; break;
        case 4: HEAP8[p] = ret ? 1 : 0; break;
      }
    };
  
  var _emscripten_glGetBooleanv = (name_, p) => emscriptenWebGLGet(name_, p, 4);

  
  var _emscripten_glGetBufferParameteriv = (target, value, data) => {
      if (!data) {
        // GLES2 specification does not specify how to behave if data is a null
        // pointer. Since calling this function does not make sense if data ==
        // null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      HEAP32[((data)>>2)] = GLctx.getBufferParameter(target, value);
    };

  var _emscripten_glGetError = () => {
      var error = GLctx.getError() || GL.lastError;
      GL.lastError = 0/*GL_NO_ERROR*/;
      return error;
    };

  
  var _emscripten_glGetFloatv = (name_, p) => emscriptenWebGLGet(name_, p, 2);

  
  var _emscripten_glGetFramebufferAttachmentParameteriv = (target, attachment, pname, params) => {
      var result = GLctx.getFramebufferAttachmentParameter(target, attachment, pname);
      if (result instanceof WebGLRenderbuffer ||
          result instanceof WebGLTexture) {
        result = result.name | 0;
      }
      HEAP32[((params)>>2)] = result;
    };

  
  var _emscripten_glGetIntegerv = (name_, p) => emscriptenWebGLGet(name_, p, 0);

  
  var _emscripten_glGetProgramInfoLog = (program, maxLength, length, infoLog) => {
      var log = GLctx.getProgramInfoLog(GL.programs[program]);
      if (log === null) log = '(unknown error)';
      var numBytesWrittenExclNull = (maxLength > 0 && infoLog) ? stringToUTF8(log, infoLog, maxLength) : 0;
      if (length) HEAP32[((length)>>2)] = numBytesWrittenExclNull;
    };

  
  var _emscripten_glGetProgramiv = (program, pname, p) => {
      if (!p) {
        // GLES2 specification does not specify how to behave if p is a null
        // pointer. Since calling this function does not make sense if p == null,
        // issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
  
      if (program >= GL.counter) {
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
  
      program = GL.programs[program];
  
      if (pname == 0x8B84) { // GL_INFO_LOG_LENGTH
        var log = GLctx.getProgramInfoLog(program);
        if (log === null) log = '(unknown error)';
        HEAP32[((p)>>2)] = log.length + 1;
      } else if (pname == 0x8B87 /* GL_ACTIVE_UNIFORM_MAX_LENGTH */) {
        if (!program.maxUniformLength) {
          var numActiveUniforms = GLctx.getProgramParameter(program, 0x8B86/*GL_ACTIVE_UNIFORMS*/);
          for (var i = 0; i < numActiveUniforms; ++i) {
            program.maxUniformLength = Math.max(program.maxUniformLength, GLctx.getActiveUniform(program, i).name.length+1);
          }
        }
        HEAP32[((p)>>2)] = program.maxUniformLength;
      } else if (pname == 0x8B8A /* GL_ACTIVE_ATTRIBUTE_MAX_LENGTH */) {
        if (!program.maxAttributeLength) {
          var numActiveAttributes = GLctx.getProgramParameter(program, 0x8B89/*GL_ACTIVE_ATTRIBUTES*/);
          for (var i = 0; i < numActiveAttributes; ++i) {
            program.maxAttributeLength = Math.max(program.maxAttributeLength, GLctx.getActiveAttrib(program, i).name.length+1);
          }
        }
        HEAP32[((p)>>2)] = program.maxAttributeLength;
      } else if (pname == 0x8A35 /* GL_ACTIVE_UNIFORM_BLOCK_MAX_NAME_LENGTH */) {
        if (!program.maxUniformBlockNameLength) {
          var numActiveUniformBlocks = GLctx.getProgramParameter(program, 0x8A36/*GL_ACTIVE_UNIFORM_BLOCKS*/);
          for (var i = 0; i < numActiveUniformBlocks; ++i) {
            program.maxUniformBlockNameLength = Math.max(program.maxUniformBlockNameLength, GLctx.getActiveUniformBlockName(program, i).length+1);
          }
        }
        HEAP32[((p)>>2)] = program.maxUniformBlockNameLength;
      } else {
        HEAP32[((p)>>2)] = GLctx.getProgramParameter(program, pname);
      }
    };

  
  var _emscripten_glGetQueryObjecti64vEXT = (id, pname, params) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null pointer. Since calling this function does not make sense
        // if p == null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      var query = GL.queries[id];
      var param;
      {
        param = GLctx.disjointTimerQueryExt['getQueryObjectEXT'](query, pname);
      }
      var ret;
      if (typeof param == 'boolean') {
        ret = param ? 1 : 0;
      } else {
        ret = param;
      }
      writeI53ToI64(params, ret);
    };

  
  var _emscripten_glGetQueryObjectivEXT = (id, pname, params) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null pointer. Since calling this function does not make sense
        // if p == null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      var query = GL.queries[id];
      var param = GLctx.disjointTimerQueryExt['getQueryObjectEXT'](query, pname);
      var ret;
      if (typeof param == 'boolean') {
        ret = param ? 1 : 0;
      } else {
        ret = param;
      }
      HEAP32[((params)>>2)] = ret;
    };

  
  var _glGetQueryObjecti64vEXT = _emscripten_glGetQueryObjecti64vEXT;
  var _emscripten_glGetQueryObjectui64vEXT = _glGetQueryObjecti64vEXT;

  
  var _glGetQueryObjectivEXT = _emscripten_glGetQueryObjectivEXT;
  var _emscripten_glGetQueryObjectuivEXT = _glGetQueryObjectivEXT;

  
  var _emscripten_glGetQueryivEXT = (target, pname, params) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null pointer. Since calling this function does not make sense
        // if p == null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      HEAP32[((params)>>2)] = GLctx.disjointTimerQueryExt['getQueryEXT'](target, pname);
    };

  
  var _emscripten_glGetRenderbufferParameteriv = (target, pname, params) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null pointer. Since calling this function does not make sense
        // if params == null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      HEAP32[((params)>>2)] = GLctx.getRenderbufferParameter(target, pname);
    };

  
  
  var _emscripten_glGetShaderInfoLog = (shader, maxLength, length, infoLog) => {
      var log = GLctx.getShaderInfoLog(GL.shaders[shader]);
      if (log === null) log = '(unknown error)';
      var numBytesWrittenExclNull = (maxLength > 0 && infoLog) ? stringToUTF8(log, infoLog, maxLength) : 0;
      if (length) HEAP32[((length)>>2)] = numBytesWrittenExclNull;
    };

  
  var _emscripten_glGetShaderPrecisionFormat = (shaderType, precisionType, range, precision) => {
      var result = GLctx.getShaderPrecisionFormat(shaderType, precisionType);
      HEAP32[((range)>>2)] = result.rangeMin;
      HEAP32[(((range)+(4))>>2)] = result.rangeMax;
      HEAP32[((precision)>>2)] = result.precision;
    };

  
  var _emscripten_glGetShaderSource = (shader, bufSize, length, source) => {
      var result = GLctx.getShaderSource(GL.shaders[shader]);
      if (!result) return; // If an error occurs, nothing will be written to length or source.
      var numBytesWrittenExclNull = (bufSize > 0 && source) ? stringToUTF8(result, source, bufSize) : 0;
      if (length) HEAP32[((length)>>2)] = numBytesWrittenExclNull;
    };

  
  var _emscripten_glGetShaderiv = (shader, pname, p) => {
      if (!p) {
        // GLES2 specification does not specify how to behave if p is a null
        // pointer. Since calling this function does not make sense if p == null,
        // issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      if (pname == 0x8B84) { // GL_INFO_LOG_LENGTH
        var log = GLctx.getShaderInfoLog(GL.shaders[shader]);
        if (log === null) log = '(unknown error)';
        // The GLES2 specification says that if the shader has an empty info log,
        // a value of 0 is returned. Otherwise the log has a null char appended.
        // (An empty string is falsey, so we can just check that instead of
        // looking at log.length.)
        var logLength = log ? log.length + 1 : 0;
        HEAP32[((p)>>2)] = logLength;
      } else if (pname == 0x8B88) { // GL_SHADER_SOURCE_LENGTH
        var source = GLctx.getShaderSource(GL.shaders[shader]);
        // source may be a null, or the empty string, both of which are falsey
        // values that we report a 0 length for.
        var sourceLength = source ? source.length + 1 : 0;
        HEAP32[((p)>>2)] = sourceLength;
      } else {
        HEAP32[((p)>>2)] = GLctx.getShaderParameter(GL.shaders[shader], pname);
      }
    };

  
  
  var webglGetExtensions = () => {
      var exts = getEmscriptenSupportedExtensions(GLctx);
      exts = exts.concat(exts.map((e) => 'GL_' + e));
      return exts;
    };
  
  var _emscripten_glGetString = (name_) => {
      var ret = GL.stringCache[name_];
      if (!ret) {
        switch (name_) {
          case 0x1F03 /* GL_EXTENSIONS */:
            ret = stringToNewUTF8(webglGetExtensions().join(' '));
            break;
          case 0x1F00 /* GL_VENDOR */:
          case 0x1F01 /* GL_RENDERER */:
          case 0x9245 /* UNMASKED_VENDOR_WEBGL */:
          case 0x9246 /* UNMASKED_RENDERER_WEBGL */:
            var s = GLctx.getParameter(name_);
            if (!s) {
              GL.recordError(0x500/*GL_INVALID_ENUM*/);
            }
            ret = s ? stringToNewUTF8(s) : 0;
            break;
  
          case 0x1F02 /* GL_VERSION */:
            var webGLVersion = GLctx.getParameter(0x1F02 /*GL_VERSION*/);
            // return GLES version string corresponding to the version of the WebGL context
            var glVersion = `OpenGL ES 2.0 (${webGLVersion})`;
            ret = stringToNewUTF8(glVersion);
            break;
          case 0x8B8C /* GL_SHADING_LANGUAGE_VERSION */:
            var glslVersion = GLctx.getParameter(0x8B8C /*GL_SHADING_LANGUAGE_VERSION*/);
            // extract the version number 'N.M' from the string 'WebGL GLSL ES N.M ...'
            var ver_re = /^WebGL GLSL ES ([0-9]\.[0-9][0-9]?)(?:$| .*)/;
            var ver_num = glslVersion.match(ver_re);
            if (ver_num !== null) {
              if (ver_num[1].length == 3) ver_num[1] = ver_num[1] + '0'; // ensure minor version has 2 digits
              glslVersion = `OpenGL ES GLSL ES ${ver_num[1]} (${glslVersion})`;
            }
            ret = stringToNewUTF8(glslVersion);
            break;
          default:
            GL.recordError(0x500/*GL_INVALID_ENUM*/);
            // fall through
        }
        GL.stringCache[name_] = ret;
      }
      return ret;
    };

  
  var _emscripten_glGetTexParameterfv = (target, pname, params) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null
        // pointer. Since calling this function does not make sense if p == null,
        // issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      HEAPF32[((params)>>2)] = GLctx.getTexParameter(target, pname);
    };

  
  var _emscripten_glGetTexParameteriv = (target, pname, params) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null
        // pointer. Since calling this function does not make sense if p == null,
        // issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      HEAP32[((params)>>2)] = GLctx.getTexParameter(target, pname);
    };

  /** @suppress {checkTypes} */
  var jstoi_q = (str) => parseInt(str);
  
  /** @noinline */
  var webglGetLeftBracePos = (name) => name.slice(-1) == ']' && name.lastIndexOf('[');
  
  var webglPrepareUniformLocationsBeforeFirstUse = (program) => {
      var uniformLocsById = program.uniformLocsById, // Maps GLuint -> WebGLUniformLocation
        uniformSizeAndIdsByName = program.uniformSizeAndIdsByName, // Maps name -> [uniform array length, GLuint]
        i, j;
  
      // On the first time invocation of glGetUniformLocation on this shader program:
      // initialize cache data structures and discover which uniforms are arrays.
      if (!uniformLocsById) {
        // maps GLint integer locations to WebGLUniformLocations
        program.uniformLocsById = uniformLocsById = {};
        // maps integer locations back to uniform name strings, so that we can lazily fetch uniform array locations
        program.uniformArrayNamesById = {};
  
        var numActiveUniforms = GLctx.getProgramParameter(program, 0x8B86/*GL_ACTIVE_UNIFORMS*/);
        for (i = 0; i < numActiveUniforms; ++i) {
          var u = GLctx.getActiveUniform(program, i);
          var nm = u.name;
          var sz = u.size;
          var lb = webglGetLeftBracePos(nm);
          var arrayName = lb > 0 ? nm.slice(0, lb) : nm;
  
          // Assign a new location.
          var id = program.uniformIdCounter;
          program.uniformIdCounter += sz;
          // Eagerly get the location of the uniformArray[0] base element.
          // The remaining indices >0 will be left for lazy evaluation to
          // improve performance. Those may never be needed to fetch, if the
          // application fills arrays always in full starting from the first
          // element of the array.
          uniformSizeAndIdsByName[arrayName] = [sz, id];
  
          // Store placeholder integers in place that highlight that these
          // >0 index locations are array indices pending population.
          for (j = 0; j < sz; ++j) {
            uniformLocsById[id] = j;
            program.uniformArrayNamesById[id++] = arrayName;
          }
        }
      }
    };
  
  
  
  var _emscripten_glGetUniformLocation = (program, name) => {
  
      name = UTF8ToString(name);
  
      if (program = GL.programs[program]) {
        webglPrepareUniformLocationsBeforeFirstUse(program);
        var uniformLocsById = program.uniformLocsById; // Maps GLuint -> WebGLUniformLocation
        var arrayIndex = 0;
        var uniformBaseName = name;
  
        // Invariant: when populating integer IDs for uniform locations, we must
        // maintain the precondition that arrays reside in contiguous addresses,
        // i.e. for a 'vec4 colors[10];', colors[4] must be at location
        // colors[0]+4.  However, user might call glGetUniformLocation(program,
        // "colors") for an array, so we cannot discover based on the user input
        // arguments whether the uniform we are dealing with is an array. The only
        // way to discover which uniforms are arrays is to enumerate over all the
        // active uniforms in the program.
        var leftBrace = webglGetLeftBracePos(name);
  
        // If user passed an array accessor "[index]", parse the array index off the accessor.
        if (leftBrace > 0) {
          arrayIndex = jstoi_q(name.slice(leftBrace + 1)) >>> 0; // "index]", coerce parseInt(']') with >>>0 to treat "foo[]" as "foo[0]" and foo[-1] as unsigned out-of-bounds.
          uniformBaseName = name.slice(0, leftBrace);
        }
  
        // Have we cached the location of this uniform before?
        // A pair [array length, GLint of the uniform location]
        var sizeAndId = program.uniformSizeAndIdsByName[uniformBaseName];
  
        // If a uniform with this name exists, and if its index is within the
        // array limits (if it's even an array), query the WebGLlocation, or
        // return an existing cached location.
        if (sizeAndId && arrayIndex < sizeAndId[0]) {
          arrayIndex += sizeAndId[1]; // Add the base location of the uniform to the array index offset.
          if ((uniformLocsById[arrayIndex] = uniformLocsById[arrayIndex] || GLctx.getUniformLocation(program, name))) {
            return arrayIndex;
          }
        }
      }
      else {
        // N.b. we are currently unable to distinguish between GL program IDs that
        // never existed vs GL program IDs that have been deleted, so report
        // GL_INVALID_VALUE in both cases.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
      }
      return -1;
    };

  
  var webglGetProgramUniformLocation = (program, location) => {
  
      if (program) {
        var webglLoc = program.uniformLocsById[location];
        // program.uniformLocsById[location] stores either an integer, or a
        // WebGLUniformLocation.
        // If an integer, we have not yet bound the location, so do it now. The
        // integer value specifies the array index we should bind to.
        if (typeof webglLoc == 'number') {
          program.uniformLocsById[location] = webglLoc = GLctx.getUniformLocation(program, program.uniformArrayNamesById[location] + (webglLoc > 0 ? `[${webglLoc}]` : ''));
        }
        // Else an already cached WebGLUniformLocation, return it.
        return webglLoc;
      } else {
        GL.recordError(0x502/*GL_INVALID_OPERATION*/);
      }
    };
  
  
  
  
  /** @suppress{checkTypes} */
  var emscriptenWebGLGetUniform = (program, location, params, type) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null
        // pointer. Since calling this function does not make sense if params ==
        // null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      program = GL.programs[program];
      webglPrepareUniformLocationsBeforeFirstUse(program);
      var data = GLctx.getUniform(program, webglGetProgramUniformLocation(program, location));
      if (typeof data == 'number' || typeof data == 'boolean') {
        switch (type) {
          case 0: HEAP32[((params)>>2)] = data; break;
          case 2: HEAPF32[((params)>>2)] = data; break;
        }
      } else {
        for (var i = 0; i < data.length; i++) {
          switch (type) {
            case 0: HEAP32[(((params)+(i*4))>>2)] = data[i]; break;
            case 2: HEAPF32[(((params)+(i*4))>>2)] = data[i]; break;
          }
        }
      }
    };
  
  var _emscripten_glGetUniformfv = (program, location, params) => {
      emscriptenWebGLGetUniform(program, location, params, 2);
    };

  
  var _emscripten_glGetUniformiv = (program, location, params) => {
      emscriptenWebGLGetUniform(program, location, params, 0);
    };

  
  var _emscripten_glGetVertexAttribPointerv = (index, pname, pointer) => {
      if (!pointer) {
        // GLES2 specification does not specify how to behave if pointer is a null
        // pointer. Since calling this function does not make sense if pointer ==
        // null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      HEAP32[((pointer)>>2)] = GLctx.getVertexAttribOffset(index, pname);
    };

  
  
  /** @suppress{checkTypes} */
  var emscriptenWebGLGetVertexAttrib = (index, pname, params, type) => {
      if (!params) {
        // GLES2 specification does not specify how to behave if params is a null
        // pointer. Since calling this function does not make sense if params ==
        // null, issue a GL error to notify user about it.
        GL.recordError(0x501 /* GL_INVALID_VALUE */);
        return;
      }
      var data = GLctx.getVertexAttrib(index, pname);
      if (pname == 0x889F/*VERTEX_ATTRIB_ARRAY_BUFFER_BINDING*/) {
        HEAP32[((params)>>2)] = data && data["name"];
      } else if (typeof data == 'number' || typeof data == 'boolean') {
        switch (type) {
          case 0: HEAP32[((params)>>2)] = data; break;
          case 2: HEAPF32[((params)>>2)] = data; break;
          case 5: HEAP32[((params)>>2)] = Math.fround(data); break;
        }
      } else {
        for (var i = 0; i < data.length; i++) {
          switch (type) {
            case 0: HEAP32[(((params)+(i*4))>>2)] = data[i]; break;
            case 2: HEAPF32[(((params)+(i*4))>>2)] = data[i]; break;
            case 5: HEAP32[(((params)+(i*4))>>2)] = Math.fround(data[i]); break;
          }
        }
      }
    };
  
  var _emscripten_glGetVertexAttribfv = (index, pname, params) => {
      // N.B. This function may only be called if the vertex attribute was
      // specified using the function glVertexAttrib*f(), otherwise the results
      // are undefined. (GLES3 spec 6.1.12)
      emscriptenWebGLGetVertexAttrib(index, pname, params, 2);
    };

  
  var _emscripten_glGetVertexAttribiv = (index, pname, params) => {
      // N.B. This function may only be called if the vertex attribute was
      // specified using the function glVertexAttrib*f(), otherwise the results
      // are undefined. (GLES3 spec 6.1.12)
      emscriptenWebGLGetVertexAttrib(index, pname, params, 5);
    };

  var _emscripten_glHint = (x0, x1) => GLctx.hint(x0, x1);

  var _emscripten_glIsBuffer = (buffer) => {
      var b = GL.buffers[buffer];
      if (!b) return 0;
      return GLctx.isBuffer(b);
    };

  var _emscripten_glIsEnabled = (x0) => GLctx.isEnabled(x0);

  var _emscripten_glIsFramebuffer = (framebuffer) => {
      var fb = GL.framebuffers[framebuffer];
      if (!fb) return 0;
      return GLctx.isFramebuffer(fb);
    };

  var _emscripten_glIsProgram = (program) => {
      program = GL.programs[program];
      if (!program) return 0;
      return GLctx.isProgram(program);
    };

  var _emscripten_glIsQueryEXT = (id) => {
      var query = GL.queries[id];
      if (!query) return 0;
      return GLctx.disjointTimerQueryExt['isQueryEXT'](query);
    };

  var _emscripten_glIsRenderbuffer = (renderbuffer) => {
      var rb = GL.renderbuffers[renderbuffer];
      if (!rb) return 0;
      return GLctx.isRenderbuffer(rb);
    };

  var _emscripten_glIsShader = (shader) => {
      var s = GL.shaders[shader];
      if (!s) return 0;
      return GLctx.isShader(s);
    };

  var _emscripten_glIsTexture = (id) => {
      var texture = GL.textures[id];
      if (!texture) return 0;
      return GLctx.isTexture(texture);
    };

  
  var _emscripten_glIsVertexArray = (array) => {
  
      var vao = GL.vaos[array];
      if (!vao) return 0;
      return GLctx.isVertexArray(vao);
    };
  var _glIsVertexArray = _emscripten_glIsVertexArray;
  var _emscripten_glIsVertexArrayOES = _glIsVertexArray;

  var _emscripten_glLineWidth = (x0) => GLctx.lineWidth(x0);

  var _emscripten_glLinkProgram = (program) => {
      program = GL.programs[program];
      GLctx.linkProgram(program);
      // Invalidate earlier computed uniform->ID mappings, those have now become stale
      program.uniformLocsById = 0; // Mark as null-like so that glGetUniformLocation() knows to populate this again.
      program.uniformSizeAndIdsByName = {};
  
    };

  var _emscripten_glPixelStorei = (pname, param) => {
      if (pname == 3317) {
        GL.unpackAlignment = param;
      } else if (pname == 3314) {
        GL.unpackRowLength = param;
      }
      GLctx.pixelStorei(pname, param);
    };

  var _emscripten_glPolygonModeWEBGL = (face, mode) => {
      GLctx.webglPolygonMode['polygonModeWEBGL'](face, mode);
    };

  var _emscripten_glPolygonOffset = (x0, x1) => GLctx.polygonOffset(x0, x1);

  var _emscripten_glPolygonOffsetClampEXT = (factor, units, clamp) => {
      GLctx.extPolygonOffsetClamp['polygonOffsetClampEXT'](factor, units, clamp);
    };

  var _emscripten_glQueryCounterEXT = (id, target) => {
      GLctx.disjointTimerQueryExt['queryCounterEXT'](GL.queries[id], target);
    };

  var computeUnpackAlignedImageSize = (width, height, sizePerPixel) => {
      function roundedToNextMultipleOf(x, y) {
        return (x + y - 1) & -y;
      }
      var plainRowSize = (GL.unpackRowLength || width) * sizePerPixel;
      var alignedRowSize = roundedToNextMultipleOf(plainRowSize, GL.unpackAlignment);
      return height * alignedRowSize;
    };
  
  var colorChannelsInGlTextureFormat = (format) => {
      // Micro-optimizations for size: map format to size by subtracting smallest
      // enum value (0x1902) from all values first.  Also omit the most common
      // size value (1) from the list, which is assumed by formats not on the
      // list.
      var colorChannels = {
        // 0x1902 /* GL_DEPTH_COMPONENT */ - 0x1902: 1,
        // 0x1906 /* GL_ALPHA */ - 0x1902: 1,
        5: 3,
        6: 4,
        // 0x1909 /* GL_LUMINANCE */ - 0x1902: 1,
        8: 2,
        29502: 3,
        29504: 4,
      };
      return colorChannels[format - 0x1902]||1;
    };
  
  
  
  /** @type {!Uint16Array} */
  var HEAPU16;
  
  
  
  var heapObjectForWebGLType = (type) => {
      // Micro-optimization for size: Subtract lowest GL enum number (0x1400/* GL_BYTE */) from type to compare
      // smaller values for the heap, for shorter generated code size.
      // Also the type HEAPU16 is not tested for explicitly, but any unrecognized type will return out HEAPU16.
      // (since most types are HEAPU16)
      type -= 0x1400;
  
      if (type == 1) return HEAPU8;
  
      if (type == 4) return HEAP32;
  
      if (type == 6) return HEAPF32;
  
      if (type == 5
        || type == 28922
        )
        return HEAPU32;
  
      return HEAPU16;
    };
  
  var toTypedArrayIndex = (pointer, heap) =>
      pointer >>> (31 - Math.clz32(heap.BYTES_PER_ELEMENT));
  
  var emscriptenWebGLGetTexPixelData = (type, format, width, height, pixels) => {
      var heap = heapObjectForWebGLType(type);
      var sizePerPixel = colorChannelsInGlTextureFormat(format) * heap.BYTES_PER_ELEMENT;
      var bytes = computeUnpackAlignedImageSize(width, height, sizePerPixel);
      return heap.subarray(toTypedArrayIndex(pixels, heap), toTypedArrayIndex(pixels + bytes, heap));
    };
  
  var _emscripten_glReadPixels = (x, y, width, height, format, type, pixels) => {
      var pixelData = emscriptenWebGLGetTexPixelData(type, format, width, height, pixels);
      if (!pixelData) {
        GL.recordError(0x500/*GL_INVALID_ENUM*/);
        return;
      }
      GLctx.readPixels(x, y, width, height, format, type, pixelData);
    };

  var _emscripten_glReleaseShaderCompiler = () => {
      // NOP (as allowed by GLES 2.0 spec)
    };

  var _emscripten_glRenderbufferStorage = (x0, x1, x2, x3) => GLctx.renderbufferStorage(x0, x1, x2, x3);

  var _emscripten_glSampleCoverage = (value, invert) => {
      GLctx.sampleCoverage(value, !!invert);
    };

  var _emscripten_glScissor = (x0, x1, x2, x3) => GLctx.scissor(x0, x1, x2, x3);

  var _emscripten_glShaderBinary = (count, shaders, binaryformat, binary, length) => {
      GL.recordError(0x500/*GL_INVALID_ENUM*/);
    };

  var _emscripten_glShaderSource = (shader, count, string, length) => {
      var source = GL.getSource(shader, count, string, length);
  
      GLctx.shaderSource(GL.shaders[shader], source);
    };

  var _emscripten_glStencilFunc = (x0, x1, x2) => GLctx.stencilFunc(x0, x1, x2);

  var _emscripten_glStencilFuncSeparate = (x0, x1, x2, x3) => GLctx.stencilFuncSeparate(x0, x1, x2, x3);

  var _emscripten_glStencilMask = (x0) => GLctx.stencilMask(x0);

  var _emscripten_glStencilMaskSeparate = (x0, x1) => GLctx.stencilMaskSeparate(x0, x1);

  var _emscripten_glStencilOp = (x0, x1, x2) => GLctx.stencilOp(x0, x1, x2);

  var _emscripten_glStencilOpSeparate = (x0, x1, x2, x3) => GLctx.stencilOpSeparate(x0, x1, x2, x3);

  
  var _emscripten_glTexImage2D = (target, level, internalFormat, width, height, border, format, type, pixels) => {
      var pixelData = pixels ? emscriptenWebGLGetTexPixelData(type, format, width, height, pixels) : null;
      GLctx.texImage2D(target, level, internalFormat, width, height, border, format, type, pixelData);
    };

  var _emscripten_glTexParameterf = (x0, x1, x2) => GLctx.texParameterf(x0, x1, x2);

  
  var _emscripten_glTexParameterfv = (target, pname, params) => {
      var param = HEAPF32[((params)>>2)];
      GLctx.texParameterf(target, pname, param);
    };

  var _emscripten_glTexParameteri = (x0, x1, x2) => GLctx.texParameteri(x0, x1, x2);

  
  var _emscripten_glTexParameteriv = (target, pname, params) => {
      var param = HEAP32[((params)>>2)];
      GLctx.texParameteri(target, pname, param);
    };

  
  var _emscripten_glTexSubImage2D = (target, level, xoffset, yoffset, width, height, format, type, pixels) => {
      var pixelData = pixels ? emscriptenWebGLGetTexPixelData(type, format, width, height, pixels) : null;
      GLctx.texSubImage2D(target, level, xoffset, yoffset, width, height, format, type, pixelData);
    };

  
  var webglGetUniformLocation = (location) => {
  
      return webglGetProgramUniformLocation(GLctx.currentProgram, location);
    };
  
  var _emscripten_glUniform1f = (location, v0) => {
      GLctx.uniform1f(webglGetUniformLocation(location), v0);
    };

  
  var miniTempWebGLFloatBuffers = [];
  
  
  var _emscripten_glUniform1fv = (location, count, value) => {
  
      if (count <= 288) {
        // avoid allocation when uploading few enough uniforms
        var view = miniTempWebGLFloatBuffers[count];
        for (var i = 0; i < count; ++i) {
          view[i] = HEAPF32[(((value)+(4*i))>>2)];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*4)>>2));
      }
      GLctx.uniform1fv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform1i = (location, v0) => {
      GLctx.uniform1i(webglGetUniformLocation(location), v0);
    };

  
  var miniTempWebGLIntBuffers = [];
  
  
  var _emscripten_glUniform1iv = (location, count, value) => {
  
      if (count <= 288) {
        // avoid allocation when uploading few enough uniforms
        var view = miniTempWebGLIntBuffers[count];
        for (var i = 0; i < count; ++i) {
          view[i] = HEAP32[(((value)+(4*i))>>2)];
        }
      } else
      {
        var view = HEAP32.subarray((((value)>>2)), ((value+count*4)>>2));
      }
      GLctx.uniform1iv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform2f = (location, v0, v1) => {
      GLctx.uniform2f(webglGetUniformLocation(location), v0, v1);
    };

  
  
  
  var _emscripten_glUniform2fv = (location, count, value) => {
  
      if (count <= 144) {
        // avoid allocation when uploading few enough uniforms
        count *= 2;
        var view = miniTempWebGLFloatBuffers[count];
        for (var i = 0; i < count; i += 2) {
          view[i] = HEAPF32[(((value)+(4*i))>>2)];
          view[i+1] = HEAPF32[(((value)+(4*i+4))>>2)];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*8)>>2));
      }
      GLctx.uniform2fv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform2i = (location, v0, v1) => {
      GLctx.uniform2i(webglGetUniformLocation(location), v0, v1);
    };

  
  
  
  var _emscripten_glUniform2iv = (location, count, value) => {
  
      if (count <= 144) {
        // avoid allocation when uploading few enough uniforms
        count *= 2;
        var view = miniTempWebGLIntBuffers[count];
        for (var i = 0; i < count; i += 2) {
          view[i] = HEAP32[(((value)+(4*i))>>2)];
          view[i+1] = HEAP32[(((value)+(4*i+4))>>2)];
        }
      } else
      {
        var view = HEAP32.subarray((((value)>>2)), ((value+count*8)>>2));
      }
      GLctx.uniform2iv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform3f = (location, v0, v1, v2) => {
      GLctx.uniform3f(webglGetUniformLocation(location), v0, v1, v2);
    };

  
  
  
  var _emscripten_glUniform3fv = (location, count, value) => {
  
      if (count <= 96) {
        // avoid allocation when uploading few enough uniforms
        count *= 3;
        var view = miniTempWebGLFloatBuffers[count];
        for (var i = 0; i < count; i += 3) {
          view[i] = HEAPF32[(((value)+(4*i))>>2)];
          view[i+1] = HEAPF32[(((value)+(4*i+4))>>2)];
          view[i+2] = HEAPF32[(((value)+(4*i+8))>>2)];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*12)>>2));
      }
      GLctx.uniform3fv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform3i = (location, v0, v1, v2) => {
      GLctx.uniform3i(webglGetUniformLocation(location), v0, v1, v2);
    };

  
  
  
  var _emscripten_glUniform3iv = (location, count, value) => {
  
      if (count <= 96) {
        // avoid allocation when uploading few enough uniforms
        count *= 3;
        var view = miniTempWebGLIntBuffers[count];
        for (var i = 0; i < count; i += 3) {
          view[i] = HEAP32[(((value)+(4*i))>>2)];
          view[i+1] = HEAP32[(((value)+(4*i+4))>>2)];
          view[i+2] = HEAP32[(((value)+(4*i+8))>>2)];
        }
      } else
      {
        var view = HEAP32.subarray((((value)>>2)), ((value+count*12)>>2));
      }
      GLctx.uniform3iv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform4f = (location, v0, v1, v2, v3) => {
      GLctx.uniform4f(webglGetUniformLocation(location), v0, v1, v2, v3);
    };

  
  
  
  var _emscripten_glUniform4fv = (location, count, value) => {
  
      if (count <= 72) {
        // avoid allocation when uploading few enough uniforms
        var view = miniTempWebGLFloatBuffers[4*count];
        // hoist the heap out of the loop for size and for pthreads+growth.
        var heap = HEAPF32;
        value = ((value)>>2);
        count *= 4;
        for (var i = 0; i < count; i += 4) {
          var dst = value + i;
          view[i] = heap[dst];
          view[i + 1] = heap[dst + 1];
          view[i + 2] = heap[dst + 2];
          view[i + 3] = heap[dst + 3];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*16)>>2));
      }
      GLctx.uniform4fv(webglGetUniformLocation(location), view);
    };

  
  var _emscripten_glUniform4i = (location, v0, v1, v2, v3) => {
      GLctx.uniform4i(webglGetUniformLocation(location), v0, v1, v2, v3);
    };

  
  
  
  var _emscripten_glUniform4iv = (location, count, value) => {
  
      if (count <= 72) {
        // avoid allocation when uploading few enough uniforms
        count *= 4;
        var view = miniTempWebGLIntBuffers[count];
        for (var i = 0; i < count; i += 4) {
          view[i] = HEAP32[(((value)+(4*i))>>2)];
          view[i+1] = HEAP32[(((value)+(4*i+4))>>2)];
          view[i+2] = HEAP32[(((value)+(4*i+8))>>2)];
          view[i+3] = HEAP32[(((value)+(4*i+12))>>2)];
        }
      } else
      {
        var view = HEAP32.subarray((((value)>>2)), ((value+count*16)>>2));
      }
      GLctx.uniform4iv(webglGetUniformLocation(location), view);
    };

  
  
  
  var _emscripten_glUniformMatrix2fv = (location, count, transpose, value) => {
  
      if (count <= 72) {
        // avoid allocation when uploading few enough uniforms
        count *= 4;
        var view = miniTempWebGLFloatBuffers[count];
        for (var i = 0; i < count; i += 4) {
          view[i] = HEAPF32[(((value)+(4*i))>>2)];
          view[i+1] = HEAPF32[(((value)+(4*i+4))>>2)];
          view[i+2] = HEAPF32[(((value)+(4*i+8))>>2)];
          view[i+3] = HEAPF32[(((value)+(4*i+12))>>2)];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*16)>>2));
      }
      GLctx.uniformMatrix2fv(webglGetUniformLocation(location), !!transpose, view);
    };

  
  
  
  var _emscripten_glUniformMatrix3fv = (location, count, transpose, value) => {
  
      if (count <= 32) {
        // avoid allocation when uploading few enough uniforms
        count *= 9;
        var view = miniTempWebGLFloatBuffers[count];
        for (var i = 0; i < count; i += 9) {
          view[i] = HEAPF32[(((value)+(4*i))>>2)];
          view[i+1] = HEAPF32[(((value)+(4*i+4))>>2)];
          view[i+2] = HEAPF32[(((value)+(4*i+8))>>2)];
          view[i+3] = HEAPF32[(((value)+(4*i+12))>>2)];
          view[i+4] = HEAPF32[(((value)+(4*i+16))>>2)];
          view[i+5] = HEAPF32[(((value)+(4*i+20))>>2)];
          view[i+6] = HEAPF32[(((value)+(4*i+24))>>2)];
          view[i+7] = HEAPF32[(((value)+(4*i+28))>>2)];
          view[i+8] = HEAPF32[(((value)+(4*i+32))>>2)];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*36)>>2));
      }
      GLctx.uniformMatrix3fv(webglGetUniformLocation(location), !!transpose, view);
    };

  
  
  
  var _emscripten_glUniformMatrix4fv = (location, count, transpose, value) => {
  
      if (count <= 18) {
        // avoid allocation when uploading few enough uniforms
        var view = miniTempWebGLFloatBuffers[16*count];
        // hoist the heap out of the loop for size and for pthreads+growth.
        var heap = HEAPF32;
        value = ((value)>>2);
        count *= 16;
        for (var i = 0; i < count; i += 16) {
          var dst = value + i;
          view[i] = heap[dst];
          view[i + 1] = heap[dst + 1];
          view[i + 2] = heap[dst + 2];
          view[i + 3] = heap[dst + 3];
          view[i + 4] = heap[dst + 4];
          view[i + 5] = heap[dst + 5];
          view[i + 6] = heap[dst + 6];
          view[i + 7] = heap[dst + 7];
          view[i + 8] = heap[dst + 8];
          view[i + 9] = heap[dst + 9];
          view[i + 10] = heap[dst + 10];
          view[i + 11] = heap[dst + 11];
          view[i + 12] = heap[dst + 12];
          view[i + 13] = heap[dst + 13];
          view[i + 14] = heap[dst + 14];
          view[i + 15] = heap[dst + 15];
        }
      } else
      {
        var view = HEAPF32.subarray((((value)>>2)), ((value+count*64)>>2));
      }
      GLctx.uniformMatrix4fv(webglGetUniformLocation(location), !!transpose, view);
    };

  var _emscripten_glUseProgram = (program) => {
      program = GL.programs[program];
      GLctx.useProgram(program);
      // Record the currently active program so that we can access the uniform
      // mapping table of that program.
      GLctx.currentProgram = program;
    };

  var _emscripten_glValidateProgram = (program) => {
      GLctx.validateProgram(GL.programs[program]);
    };

  var _emscripten_glVertexAttrib1f = (x0, x1) => GLctx.vertexAttrib1f(x0, x1);

  
  var _emscripten_glVertexAttrib1fv = (index, v) => {
  
      GLctx.vertexAttrib1f(index, HEAPF32[v>>2]);
    };

  var _emscripten_glVertexAttrib2f = (x0, x1, x2) => GLctx.vertexAttrib2f(x0, x1, x2);

  
  var _emscripten_glVertexAttrib2fv = (index, v) => {
  
      GLctx.vertexAttrib2f(index, HEAPF32[v>>2], HEAPF32[v+4>>2]);
    };

  var _emscripten_glVertexAttrib3f = (x0, x1, x2, x3) => GLctx.vertexAttrib3f(x0, x1, x2, x3);

  
  var _emscripten_glVertexAttrib3fv = (index, v) => {
  
      GLctx.vertexAttrib3f(index, HEAPF32[v>>2], HEAPF32[v+4>>2], HEAPF32[v+8>>2]);
    };

  var _emscripten_glVertexAttrib4f = (x0, x1, x2, x3, x4) => GLctx.vertexAttrib4f(x0, x1, x2, x3, x4);

  
  var _emscripten_glVertexAttrib4fv = (index, v) => {
  
      GLctx.vertexAttrib4f(index, HEAPF32[v>>2], HEAPF32[v+4>>2], HEAPF32[v+8>>2], HEAPF32[v+12>>2]);
    };

  
  var _emscripten_glVertexAttribDivisor = (index, divisor) => {
      GLctx.vertexAttribDivisor(index, divisor);
    };
  var _glVertexAttribDivisor = _emscripten_glVertexAttribDivisor;
  var _emscripten_glVertexAttribDivisorANGLE = _glVertexAttribDivisor;

  var _emscripten_glVertexAttribPointer = (index, size, type, normalized, stride, ptr) => {
      GLctx.vertexAttribPointer(index, size, type, !!normalized, stride, ptr);
    };

  var _emscripten_glViewport = (x0, x1, x2, x3) => GLctx.viewport(x0, x1, x2, x3);

  var _emscripten_has_asyncify = () => 1;

  
  
  var doRequestFullscreen = (target, strategy) => {
      if (!JSEvents.fullscreenEnabled()) return -1;
      target = findEventTarget(target);
      if (!target) return -4;
  
      if (!target.requestFullscreen
        // Safari didn't Element.requestFullscreen support until 16.4
        // See: https://developer.mozilla.org/en-US/docs/Web/API/Element/requestFullscreen
        && !target.webkitRequestFullscreen
        ) {
        return -3;
      }
  
      // Queue this function call if we're not currently in an event handler and
      // the user saw it appropriate to do so.
      if (!JSEvents.canPerformEventHandlerRequests()) {
        if (strategy.deferUntilInEventHandler) {
          JSEvents.deferCall(JSEvents_requestFullscreen, 1 /* priority over pointer lock */, [target, strategy]);
          return 1;
        }
        return -2;
      }
  
      return JSEvents_requestFullscreen(target, strategy);
    };
  
  var _emscripten_request_fullscreen_strategy = (target, deferUntilInEventHandler, fullscreenStrategy) => {
      var strategy = {
        scaleMode: HEAP32[((fullscreenStrategy)>>2)],
        canvasResolutionScaleMode: HEAP32[(((fullscreenStrategy)+(4))>>2)],
        filteringMode: HEAP32[(((fullscreenStrategy)+(8))>>2)],
        deferUntilInEventHandler,
        canvasResizedCallback: HEAP32[(((fullscreenStrategy)+(12))>>2)],
        canvasResizedCallbackUserData: HEAP32[(((fullscreenStrategy)+(16))>>2)]
      };
  
      return doRequestFullscreen(target, strategy);
    };

  
  
  var _emscripten_request_pointerlock = (target, deferUntilInEventHandler) => {
      target = findEventTarget(target);
      if (!target) return -4;
      if (!target.requestPointerLock) {
        return -1;
      }
  
      // Queue this function call if we're not currently in an event handler and
      // the user saw it appropriate to do so.
      if (!JSEvents.canPerformEventHandlerRequests()) {
        if (deferUntilInEventHandler) {
          JSEvents.deferCall(requestPointerLock, 2 /* priority below fullscreen */, [target]);
          return 1;
        }
        return -2;
      }
  
      return requestPointerLock(target);
    };

  var getHeapMax = () =>
      // Stay one Wasm page short of 4GB: while e.g. Chrome is able to allocate
      // full 4GB Wasm memories, the size will wrap back to 0 bytes in Wasm side
      // for any code that deals with heap sizes, which would require special
      // casing all heap size related code to treat 0 specially.
      2147483648;
  
  var alignMemory = (size, alignment) => {
      return Math.ceil(size / alignment) * alignment;
    };
  
  var growMemory = (size) => {
      var oldHeapSize = wasmMemory.buffer.byteLength;
      var pages = ((size - oldHeapSize + 65535) / 65536) | 0;
      try {
        // round size grow request up to wasm page size (fixed 64KB per spec)
        wasmMemory.grow(pages); // .grow() takes a delta compared to the previous size
        updateMemoryViews();
        return 1 /*success*/;
      } catch(e) {
      }
      // implicit 0 return to save code size (caller will cast 'undefined' into 0
      // anyhow)
    };
  
  var _emscripten_resize_heap = (requestedSize) => {
      var oldSize = HEAPU8.length;
      // With CAN_ADDRESS_2GB or MEMORY64, pointers are already unsigned.
      requestedSize >>>= 0;
      // With multithreaded builds, races can happen (another thread might increase the size
      // in between), so return a failure, and let the caller retry.
  
      // Memory resize rules:
      // 1.  Always increase heap size to at least the requested size, rounded up
      //     to next page multiple.
      // 2a. If MEMORY_GROWTH_LINEAR_STEP == -1, excessively resize the heap
      //     geometrically: increase the heap size according to
      //     MEMORY_GROWTH_GEOMETRIC_STEP factor (default +20%), At most
      //     overreserve by MEMORY_GROWTH_GEOMETRIC_CAP bytes (default 96MB).
      // 2b. If MEMORY_GROWTH_LINEAR_STEP != -1, excessively resize the heap
      //     linearly: increase the heap size by at least
      //     MEMORY_GROWTH_LINEAR_STEP bytes.
      // 3.  Max size for the heap is capped at 2048MB-WASM_PAGE_SIZE, or by
      //     MAXIMUM_MEMORY, or by ASAN limit, depending on which is smallest
      // 4.  If we were unable to allocate as much memory, it may be due to
      //     over-eager decision to excessively reserve due to (3) above.
      //     Hence if an allocation fails, cut down on the amount of excess
      //     growth, in an attempt to succeed to perform a smaller allocation.
  
      // A limit is set for how much we can grow. We should not exceed that
      // (the wasm binary specifies it, so if we tried, we'd fail anyhow).
      var maxHeapSize = getHeapMax();
      if (requestedSize > maxHeapSize) {
        return false;
      }
  
      // Loop through potential heap size increases. If we attempt a too eager
      // reservation that fails, cut down on the attempted size and reserve a
      // smaller bump instead. (max 3 times, chosen somewhat arbitrarily)
      for (var cutDown = 1; cutDown <= 4; cutDown *= 2) {
        var overGrownHeapSize = oldSize * (1 + 0.2 / cutDown); // ensure geometric growth
        // but limit overreserving (default to capping at +96MB overgrowth at most)
        overGrownHeapSize = Math.min(overGrownHeapSize, requestedSize + 100663296 );
  
        var newSize = Math.min(maxHeapSize, alignMemory(Math.max(requestedSize, overGrownHeapSize), 65536));
  
        var replacement = growMemory(newSize);
        if (replacement) {
  
          return true;
        }
      }
      return false;
    };

  /** @suppress {checkTypes} */
  var _emscripten_sample_gamepad_data = () => {
      try {
        if (navigator.getGamepads) return (JSEvents.lastGamepadState = navigator.getGamepads())
          ? 0 : -1;
      } catch(e) {
        navigator.getGamepads = null; // Disable getGamepads() so that it won't be attempted to be used again.
      }
      return -1;
    };

  
  
  var registerBeforeUnloadEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString) => {
      var beforeUnloadEventHandlerFunc = (e) => {
        // Note: This is always called on the main browser thread, since it needs synchronously return a value!
        var confirmationMessage = ((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, 0, userData);
  
        if (confirmationMessage) {
          confirmationMessage = UTF8ToString(confirmationMessage);
        }
        if (confirmationMessage) {
          e.preventDefault();
          e.returnValue = confirmationMessage;
          return confirmationMessage;
        }
      };
  
      var eventHandler = {
        target: findEventTarget(target),
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: beforeUnloadEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  var _emscripten_set_beforeunload_callback_on_thread = (userData, callbackfunc, targetThread) => {
      if (typeof onbeforeunload == 'undefined') return -1;
      // beforeunload callback can only be registered on the main browser thread, because the page will go away immediately after returning from the handler,
      // and there is no time to start proxying it anywhere.
      if (targetThread !== 1) return -5;
      return registerBeforeUnloadEventCallback(2, userData, true, callbackfunc, 28, 'beforeunload');
    };

  
  
  
  var registerFocusEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 256;
      JSEvents.focusEvent ||= _malloc(eventSize);
  
      var focusEventHandlerFunc = (e) => {
        var nodeName = JSEvents.getNodeNameForTarget(e.target);
        var id = e.target.id ?? '';
  
        var focusEvent = JSEvents.focusEvent;
        stringToUTF8(nodeName, focusEvent + 0, 128);
        stringToUTF8(id, focusEvent + 128, 128);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, focusEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target: findEventTarget(target),
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: focusEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  var _emscripten_set_blur_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerFocusEventCallback(target, userData, useCapture, callbackfunc, 12, 'blur', targetThread);


  var _emscripten_set_element_css_size = (target, width, height) => {
      target = findEventTarget(target);
      if (!target) return -4;
  
      target.style.width = width + 'px';
      target.style.height = height + 'px';
  
      return 0;
    };

  var _emscripten_set_focus_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerFocusEventCallback(target, userData, useCapture, callbackfunc, 13, 'focus', targetThread);

  
  
  
  
  
  
  var fillFullscreenChangeEventData = (eventStruct) => {
      var fullscreenElement = getFullscreenElement();
      var isFullscreen = !!fullscreenElement;
      // Assigning a boolean to HEAP32 with expected type coercion.
      /** @suppress{checkTypes} */
      HEAP8[eventStruct] = isFullscreen;
      HEAP8[(eventStruct)+(1)] = JSEvents.fullscreenEnabled();
      // If transitioning to fullscreen, report info about the element that is now fullscreen.
      // If transitioning to windowed mode, report info about the element that just was fullscreen.
      var reportedElement = isFullscreen ? fullscreenElement : JSEvents.previousFullscreenElement;
      var nodeName = JSEvents.getNodeNameForTarget(reportedElement);
      var id = reportedElement?.id ?? '';
      stringToUTF8(nodeName, eventStruct + 2, 128);
      stringToUTF8(id, eventStruct + 130, 128);
      HEAP32[(((eventStruct)+(260))>>2)] = reportedElement?.clientWidth ?? 0;
      HEAP32[(((eventStruct)+(264))>>2)] = reportedElement?.clientHeight ?? 0;
      HEAP32[(((eventStruct)+(268))>>2)] = screen.width;
      HEAP32[(((eventStruct)+(272))>>2)] = screen.height;
      if (isFullscreen) {
        JSEvents.previousFullscreenElement = fullscreenElement;
      }
    };
  
  var registerFullscreenChangeEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 276;
      JSEvents.fullscreenChangeEvent ||= _malloc(eventSize);
  
      var fullscreenChangeEventHandlerFunc = (e) => {
        var fullscreenChangeEvent = JSEvents.fullscreenChangeEvent;
        fillFullscreenChangeEventData(fullscreenChangeEvent);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, fullscreenChangeEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: fullscreenChangeEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  
  var _emscripten_set_fullscreenchange_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) => {
      if (!JSEvents.fullscreenEnabled()) return -1;
      target = findEventTarget(target);
      if (!target) return -4;
  
      // TODO: When this block is removed, also change test/test_html5_remove_event_listener.c test expectation on emscripten_set_fullscreenchange_callback().
      registerFullscreenChangeEventCallback(target, userData, useCapture, callbackfunc, 19, 'webkitfullscreenchange', targetThread);
  
      return registerFullscreenChangeEventCallback(target, userData, useCapture, callbackfunc, 19, 'fullscreenchange', targetThread);
    };

  
  
  
  var registerGamepadEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 1240;
      JSEvents.gamepadEvent ||= _malloc(eventSize);
  
      var gamepadEventHandlerFunc = (e) => {
        var gamepadEvent = JSEvents.gamepadEvent;
        fillGamepadEventData(gamepadEvent, e['gamepad']);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, gamepadEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target: findEventTarget(target),
        allowsDeferredCalls: true,
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: gamepadEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  
  var _emscripten_set_gamepadconnected_callback_on_thread = (userData, useCapture, callbackfunc, targetThread) => {
      if (_emscripten_sample_gamepad_data()) return -1;
      return registerGamepadEventCallback(2, userData, useCapture, callbackfunc, 26, 'gamepadconnected', targetThread);
    };

  
  var _emscripten_set_gamepaddisconnected_callback_on_thread = (userData, useCapture, callbackfunc, targetThread) => {
      if (_emscripten_sample_gamepad_data()) return -1;
      return registerGamepadEventCallback(2, userData, useCapture, callbackfunc, 27, 'gamepaddisconnected', targetThread);
    };

  
  
  
  
  
  
  var registerKeyEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 160;
      JSEvents.keyEvent ||= _malloc(eventSize);
  
      var keyEventHandlerFunc = (e) => {
  
        var keyEventData = JSEvents.keyEvent;
        HEAPF64[((keyEventData)>>3)] = e.timeStamp;
  
        var idx = ((keyEventData)>>2);
  
        HEAP32[idx + 2] = e.location;
        HEAP8[keyEventData + 12] = e.ctrlKey;
        HEAP8[keyEventData + 13] = e.shiftKey;
        HEAP8[keyEventData + 14] = e.altKey;
        HEAP8[keyEventData + 15] = e.metaKey;
        HEAP8[keyEventData + 16] = e.repeat;
        HEAP32[idx + 5] = e.charCode;
        HEAP32[idx + 6] = e.keyCode;
        HEAP32[idx + 7] = e.which;
        stringToUTF8(e.key ?? '', keyEventData + 32, 32);
        stringToUTF8(e.code ?? '', keyEventData + 64, 32);
        stringToUTF8(e.char ?? '', keyEventData + 96, 32);
        stringToUTF8(e.locale ?? '', keyEventData + 128, 32);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, keyEventData, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target: findEventTarget(target),
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: keyEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  var _emscripten_set_keydown_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerKeyEventCallback(target, userData, useCapture, callbackfunc, 2, 'keydown', targetThread);

  var _emscripten_set_keypress_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerKeyEventCallback(target, userData, useCapture, callbackfunc, 1, 'keypress', targetThread);

  var _emscripten_set_keyup_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerKeyEventCallback(target, userData, useCapture, callbackfunc, 3, 'keyup', targetThread);

  
  
  
  
  
  var fillMouseEventData = (eventStruct, e, target) => {
      HEAPF64[((eventStruct)>>3)] = e.timeStamp;
      var idx = ((eventStruct)>>2);
      HEAP32[idx + 2] = e.screenX;
      HEAP32[idx + 3] = e.screenY;
      HEAP32[idx + 4] = e.clientX;
      HEAP32[idx + 5] = e.clientY;
      HEAP8[eventStruct + 24] = e.ctrlKey;
      HEAP8[eventStruct + 25] = e.shiftKey;
      HEAP8[eventStruct + 26] = e.altKey;
      HEAP8[eventStruct + 27] = e.metaKey;
      HEAP16[idx*2 + 14] = e.button;
      HEAP16[idx*2 + 15] = e.buttons;
      HEAP32[idx + 8] = e.movementX;
      HEAP32[idx + 9] = e.movementY;
  
      // Note: rect contains doubles (truncated to placate SAFE_HEAP, which is the same behaviour when writing to HEAP32 anyway)
      var rect = getBoundingClientRect(target);
      HEAP32[idx + 10] = e.clientX - (rect.left | 0);
      HEAP32[idx + 11] = e.clientY - (rect.top  | 0);
    };
  
  
  var registerMouseEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 64;
      JSEvents.mouseEvent ||= _malloc(eventSize);
      target = findEventTarget(target);
  
      var mouseEventHandlerFunc = (e) => {
        // TODO: Make this access thread safe, or this could update live while app is reading it.
        fillMouseEventData(JSEvents.mouseEvent, e, target);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, JSEvents.mouseEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        allowsDeferredCalls: eventTypeString != 'mousemove' && eventTypeString != 'mouseenter' && eventTypeString != 'mouseleave', // Mouse move events do not allow fullscreen/pointer lock requests to be handled in them!
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: mouseEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  var _emscripten_set_mousedown_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerMouseEventCallback(target, userData, useCapture, callbackfunc, 5, 'mousedown', targetThread);

  var _emscripten_set_mouseenter_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerMouseEventCallback(target, userData, useCapture, callbackfunc, 33, 'mouseenter', targetThread);

  var _emscripten_set_mouseleave_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerMouseEventCallback(target, userData, useCapture, callbackfunc, 34, 'mouseleave', targetThread);

  var _emscripten_set_mousemove_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerMouseEventCallback(target, userData, useCapture, callbackfunc, 8, 'mousemove', targetThread);

  var _emscripten_set_mouseup_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerMouseEventCallback(target, userData, useCapture, callbackfunc, 6, 'mouseup', targetThread);

  
  
  
  
  var fillPointerlockChangeEventData = (eventStruct) => {
      var pointerLockElement = document.pointerLockElement;
      var isPointerlocked = !!pointerLockElement;
      // Assigning a boolean to HEAP32 with expected type coercion.
      /** @suppress{checkTypes} */
      HEAP8[eventStruct] = isPointerlocked;
      var nodeName = JSEvents.getNodeNameForTarget(pointerLockElement);
      var id = pointerLockElement?.id ?? '';
      stringToUTF8(nodeName, eventStruct + 1, 128);
      stringToUTF8(id, eventStruct + 129, 128);
    };
  
  var registerPointerlockChangeEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 257;
      JSEvents.pointerlockChangeEvent ||= _malloc(eventSize);
  
      var pointerlockChangeEventHandlerFunc = (e) => {
        var pointerlockChangeEvent = JSEvents.pointerlockChangeEvent;
        fillPointerlockChangeEventData(pointerlockChangeEvent);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, pointerlockChangeEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: pointerlockChangeEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  
  var _emscripten_set_pointerlockchange_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) => {
      if (!document.body?.requestPointerLock) {
        return -1;
      }
  
      target = findEventTarget(target);
      if (!target) return -4;
      return registerPointerlockChangeEventCallback(target, userData, useCapture, callbackfunc, 20, 'pointerlockchange', targetThread);
    };

  
  
  
  var registerUiEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 36;
      JSEvents.uiEvent ||= _malloc(eventSize);
  
      target = findEventTarget(target);
  
      var uiEventHandlerFunc = (e) => {
        if (e.target != target) {
          // Never take ui events such as scroll via a 'bubbled' route, but always from the direct element that
          // was targeted. Otherwise e.g. if app logs a message in response to a page scroll, the Emscripten log
          // message box could cause to scroll, generating a new (bubbled) scroll message, causing a new log print,
          // causing a new scroll, etc..
          return;
        }
        var b = document.body; // Take document.body to a variable, Closure compiler does not outline access to it on its own.
        if (!b) {
          // During a page unload 'body' can be null, with "Cannot read property 'clientWidth' of null" being thrown
          return;
        }
        var uiEvent = JSEvents.uiEvent;
        HEAP32[((uiEvent)>>2)] = 0; // always zero for resize and scroll
        HEAP32[(((uiEvent)+(4))>>2)] = b.clientWidth;
        HEAP32[(((uiEvent)+(8))>>2)] = b.clientHeight;
        HEAP32[(((uiEvent)+(12))>>2)] = innerWidth;
        HEAP32[(((uiEvent)+(16))>>2)] = innerHeight;
        HEAP32[(((uiEvent)+(20))>>2)] = outerWidth;
        HEAP32[(((uiEvent)+(24))>>2)] = outerHeight;
        HEAP32[(((uiEvent)+(28))>>2)] = pageXOffset | 0; // scroll offsets are float
        HEAP32[(((uiEvent)+(32))>>2)] = pageYOffset | 0;
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, uiEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: uiEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  var _emscripten_set_resize_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerUiEventCallback(target, userData, useCapture, callbackfunc, 10, 'resize', targetThread);

  
  
  
  
  
  
  var registerTouchEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 1552;
      JSEvents.touchEvent ||= _malloc(eventSize);
  
      target = findEventTarget(target);
  
      var touchEventHandlerFunc = (e) => {
        var t, touches = {}, et = e.touches;
        // To ease marshalling different kinds of touches that browser reports (all touches are listed in e.touches,
        // only changed touches in e.changedTouches, and touches on target at a.targetTouches), mark a boolean in
        // each Touch object so that we can later loop only once over all touches we see to marshall over to Wasm.
  
        for (let t of et) {
          // Browser might recycle the generated Touch objects between each frame (Firefox on Android), so reset any
          // changed/target states we may have set from previous frame.
          t.isChanged = t.onTarget = 0;
          touches[t.identifier] = t;
        }
        // Mark which touches are part of the changedTouches list.
        for (let t of e.changedTouches) {
          t.isChanged = 1;
          touches[t.identifier] = t;
        }
        // Mark which touches are part of the targetTouches list.
        for (let t of e.targetTouches) {
          touches[t.identifier].onTarget = 1;
        }
  
        var touchEvent = JSEvents.touchEvent;
        HEAPF64[((touchEvent)>>3)] = e.timeStamp;
        HEAP8[touchEvent + 12] = e.ctrlKey;
        HEAP8[touchEvent + 13] = e.shiftKey;
        HEAP8[touchEvent + 14] = e.altKey;
        HEAP8[touchEvent + 15] = e.metaKey;
        var idx = touchEvent + 16;
        var targetRect = getBoundingClientRect(target);
        var numTouches = 0;
        for (let t of Object.values(touches)) {
          var idx32 = ((idx)>>2); // Pre-shift the ptr to index to HEAP32 to save code size
          HEAP32[idx32 + 0] = t.identifier;
          HEAP32[idx32 + 1] = t.screenX;
          HEAP32[idx32 + 2] = t.screenY;
          HEAP32[idx32 + 3] = t.clientX;
          HEAP32[idx32 + 4] = t.clientY;
          HEAP32[idx32 + 5] = t.pageX;
          HEAP32[idx32 + 6] = t.pageY;
          HEAP8[idx + 28] = t.isChanged;
          HEAP8[idx + 29] = t.onTarget;
          HEAP32[idx32 + 8] = t.clientX - (targetRect.left | 0);
          HEAP32[idx32 + 9] = t.clientY - (targetRect.top  | 0);
  
          idx += 48;
  
          if (++numTouches > 31) {
            break;
          }
        }
        HEAP32[(((touchEvent)+(8))>>2)] = numTouches;
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, touchEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        allowsDeferredCalls: eventTypeString == 'touchstart' || eventTypeString == 'touchend',
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: touchEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  var _emscripten_set_touchcancel_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerTouchEventCallback(target, userData, useCapture, callbackfunc, 25, 'touchcancel', targetThread);

  var _emscripten_set_touchend_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerTouchEventCallback(target, userData, useCapture, callbackfunc, 23, 'touchend', targetThread);

  var _emscripten_set_touchmove_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerTouchEventCallback(target, userData, useCapture, callbackfunc, 24, 'touchmove', targetThread);

  var _emscripten_set_touchstart_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) =>
      registerTouchEventCallback(target, userData, useCapture, callbackfunc, 22, 'touchstart', targetThread);

  
  
  var fillVisibilityChangeEventData = (eventStruct) => {
      var visibilityStates = [ 'hidden', 'visible', 'prerender', 'unloaded' ];
      var visibilityState = visibilityStates.indexOf(document.visibilityState);
  
      // Assigning a boolean to HEAP32 with expected type coercion.
      /** @suppress{checkTypes} */
      HEAP8[eventStruct] = document.hidden;
      HEAP32[(((eventStruct)+(4))>>2)] = visibilityState;
    };
  
  var registerVisibilityChangeEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 8;
      JSEvents.visibilityChangeEvent ||= _malloc(eventSize);
  
      var visibilityChangeEventHandlerFunc = (e) => {
        var visibilityChangeEvent = JSEvents.visibilityChangeEvent;
        fillVisibilityChangeEventData(visibilityChangeEvent);
  
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, visibilityChangeEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: visibilityChangeEventHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  
  var _emscripten_set_visibilitychange_callback_on_thread = (userData, useCapture, callbackfunc, targetThread) => {
    if (!specialHTMLTargets[1]) {
      return -4;
    }
      return registerVisibilityChangeEventCallback(specialHTMLTargets[1], userData, useCapture, callbackfunc, 21, 'visibilitychange', targetThread);
    };

  
  
  
  
  var registerWheelEventCallback = (target, userData, useCapture, callbackfunc, eventTypeId, eventTypeString, targetThread) => {
      var eventSize = 96;
      JSEvents.wheelEvent ||= _malloc(eventSize)
  
      // The DOM Level 3 events spec event 'wheel'
      var wheelHandlerFunc = (e) => {
        var wheelEvent = JSEvents.wheelEvent;
        fillMouseEventData(wheelEvent, e, target);
        HEAPF64[(((wheelEvent)+(64))>>3)] = e["deltaX"];
        HEAPF64[(((wheelEvent)+(72))>>3)] = e["deltaY"];
        HEAPF64[(((wheelEvent)+(80))>>3)] = e["deltaZ"];
        HEAP32[(((wheelEvent)+(88))>>2)] = e["deltaMode"];
        if (((a1, a2, a3) => dynCall_iiii(callbackfunc, a1, a2, a3))(eventTypeId, wheelEvent, userData)) e.preventDefault();
      };
  
      var eventHandler = {
        target,
        allowsDeferredCalls: true,
        eventTypeString,
        eventTypeId,
        userData,
        callbackfunc,
        handlerFunc: wheelHandlerFunc,
        useCapture
      };
      return JSEvents.registerOrRemoveHandler(eventHandler);
    };
  
  var _emscripten_set_wheel_callback_on_thread = (target, userData, useCapture, callbackfunc, targetThread) => {
      target = findEventTarget(target);
      if (!target) return -4;
      if (typeof target.onwheel != 'undefined') {
        return registerWheelEventCallback(target, userData, useCapture, callbackfunc, 9, 'wheel', targetThread);
      } else {
        return -1;
      }
    };

  
  var _emscripten_set_window_title = (title) => document.title = UTF8ToString(title);

  var _emscripten_sleep = function(ms) {
    let innerFunc =  () => new Promise((resolve) => setTimeout(resolve, ms));
    return Asyncify.handleAsync(innerFunc);
  }
  ;
  _emscripten_sleep.isAsync = true;

  var ENV = {
  };
  
  var getExecutableName = () => thisProgram;
  var getEnvStrings = () => {
      if (!getEnvStrings.strings) {
        // Default values.
        var lang = (globalThis.navigator?.language ?? 'C').replace('-', '_') + '.UTF-8';
        var env = {
          'USER': 'web_user',
          'LOGNAME': 'web_user',
          'PATH': '/',
          'PWD': '/',
          'HOME': '/home/web_user',
          'LANG': lang,
          '_': getExecutableName()
        };
        // Apply the user-provided values, if any.
        for (var x in ENV) {
          // x is a key in ENV; if ENV[x] is undefined, that means it was
          // explicitly set to be so. We allow user code to do that to
          // force variables with default values to remain unset.
          if (ENV[x] === undefined) delete env[x];
          else env[x] = ENV[x];
        }
        var strings = [];
        for (var x in env) {
          strings.push(`${x}=${env[x]}`);
        }
        getEnvStrings.strings = strings;
      }
      return getEnvStrings.strings;
    };
  
  
  var _environ_get = (__environ, environ_buf) => {
      var bufSize = 0;
      var envp = 0;
      for (var string of getEnvStrings()) {
        var ptr = environ_buf + bufSize;
        HEAPU32[(((__environ)+(envp))>>2)] = ptr;
        bufSize += stringToUTF8(string, ptr, Infinity) + 1;
        envp += 4;
      }
      return 0;
    };

  
  
  var _environ_sizes_get = (penviron_count, penviron_buf_size) => {
      var strings = getEnvStrings();
      HEAPU32[((penviron_count)>>2)] = strings.length;
      var bufSize = 0;
      for (var string of strings) {
        bufSize += lengthBytesUTF8(string) + 1;
      }
      HEAPU32[((penviron_buf_size)>>2)] = bufSize;
      return 0;
    };


  function _fd_close(fd) {
  try {
  
      var stream = SYSCALLS.getStreamFromFD(fd);
      FS.close(stream);
      return 0;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return e.errno;
  }
  }
  

  
  /** @param {number=} offset */
  var doReadv = (stream, iov, iovcnt, offset) => {
      var ret = 0;
      for (var i = 0; i < iovcnt; i++) {
        var ptr = HEAPU32[((iov)>>2)];
        var len = HEAPU32[(((iov)+(4))>>2)];
        iov += 8;
        try {
          var curr = FS.read(stream, HEAP8, ptr, len, offset);
        } catch (e) {
          // On a non-blocking stream a subsequent read may would-block after we
          // already gathered data. POSIX readv is a single gather-read: return
          // what we have rather than failing the whole call.
          if (ret > 0 && e instanceof FS.ErrnoError &&
              (e.errno == 6 || e.errno == 6)) {
            break;
          }
          throw e;
        }
        if (curr < 0) return -1;
        ret += curr;
        if (curr < len) break; // nothing more to read
        if (typeof offset != 'undefined') {
          offset += curr;
        }
      }
      return ret;
    };
  
  
  function _fd_read(fd, iov, iovcnt, pnum) {
  try {
  
      var stream = SYSCALLS.getStreamFromFD(fd);
      var num = doReadv(stream, iov, iovcnt);
      HEAPU32[((pnum)>>2)] = num;
      return 0;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return e.errno;
  }
  }
  

  
  
  function _fd_seek(fd, offset, whence, newOffset) {
    offset = bigintToI53Checked(offset);
  
  
  try {
  
      if (isNaN(offset)) return 22;
      var stream = SYSCALLS.getStreamFromFD(fd);
      FS.llseek(stream, offset, whence);
      HEAP64[((newOffset)>>3)] = BigInt(stream.position);
      if (stream.getdents && !offset && whence === 0) stream.getdents = null; // reset readdir state
      return 0;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return e.errno;
  }
  ;
  }

  
  
  /** @param {number=} offset */
  var doWritev = (stream, iov, iovcnt, offset) => {
      // Gather all iovecs into one contiguous buffer and issue a single
      // FS.write, matching POSIX writev's single gather-write semantics (as
      // __syscall_sendmsg already does). Per-iovec writes fragment a stream
      // socket send into multiple segments, breaking stream byte semantics.
      if (iovcnt == 1) {
        // Single iovec: write directly from HEAP8, no gather buffer needed.
        return FS.write(stream, HEAP8, HEAPU32[((iov)>>2)], HEAPU32[(((iov)+(4))>>2)], offset);
      }
      var total = 0;
      for (var i = 0, p = iov; i < iovcnt; i++, p += 8) {
        total += HEAPU32[(((p)+(4))>>2)];
      }
      var view = new Uint8Array(total);
      var voff = 0;
      for (var i = 0; i < iovcnt; i++, iov += 8) {
        var ptr = HEAPU32[((iov)>>2)];
        var len = HEAPU32[(((iov)+(4))>>2)];
        view.set(HEAPU8.subarray(ptr, ptr + len), voff);
        voff += len;
      }
      return FS.write(stream, view, 0, total, offset);
    };
  
  
  function _fd_write(fd, iov, iovcnt, pnum) {
  try {
  
      var stream = SYSCALLS.getStreamFromFD(fd);
      var num = doWritev(stream, iov, iovcnt);
      HEAPU32[((pnum)>>2)] = num;
      return 0;
    } catch (e) {
    if (typeof FS == 'undefined' || !(e.name === 'ErrnoError')) throw e;
    return e.errno;
  }
  }
  






  var autoResumeAudioContext = (ctx) => {
      for (var event of ['keydown', 'mousedown', 'touchstart']) {
        for (var element of [document, document.getElementById('canvas')]) {
          element?.addEventListener(event, () => {
            if (ctx.state === 'suspended') ctx.resume();
          }, { 'once': true });
        }
      }
    };





  var runAndAbortIfError = (func) => {
      try {
        return func();
      } catch (e) {
        abort(e);
      }
    };
  
  
  var runtimeKeepalivePush = () => {
      runtimeKeepaliveCounter += 1;
    };
  
  var runtimeKeepalivePop = () => {
      runtimeKeepaliveCounter -= 1;
    };
  
  
  
  
  var Asyncify = {
  instrumentWasmImports(imports) {
        var importPattern = /^(invoke_.*|__asyncjs__.*)$/;
  
        for (let [x, original] of Object.entries(imports)) {
          if (typeof original == 'function') {
            let isAsyncifyImport = original.isAsync || importPattern.test(x);
          }
        }
      },
  instrumentFunction(original) {
        var wrapper = (...args) => {
          Asyncify.exportCallStack.push(original);
          try {
            return original(...args);
          } finally {
            if (!ABORT) {
              var top = Asyncify.exportCallStack.pop();
              Asyncify.maybeStopUnwind();
            }
          }
        };
        Asyncify.funcWrappers.set(original, wrapper);
        return wrapper;
      },
  instrumentWasmExports(exports) {
        var ret = {};
        for (let [x, original] of Object.entries(exports)) {
          if (typeof original == 'function') {
            var wrapper = Asyncify.instrumentFunction(original);
            ret[x] = wrapper;
          } else {
            ret[x] = original;
          }
        }
        return ret;
      },
  State:{
  Normal:0,
  Unwinding:1,
  Rewinding:2,
  Disabled:3,
  },
  state:0,
  StackSize:262144,
  currData:null,
  handleSleepReturnValue:0,
  exportCallStack:[],
  callstackFuncToId:new Map,
  callStackIdToFunc:new Map,
  funcWrappers:new Map,
  callStackId:0,
  asyncPromiseHandlers:null,
  sleepCallbacks:[],
  getCallStackId(func) {
        if (!Asyncify.callstackFuncToId.has(func)) {
          var id = Asyncify.callStackId++;
          Asyncify.callstackFuncToId.set(func, id);
          Asyncify.callStackIdToFunc.set(id, func);
        }
        return Asyncify.callstackFuncToId.get(func);
      },
  maybeStopUnwind() {
        if (Asyncify.currData &&
            Asyncify.state === Asyncify.State.Unwinding &&
            !Asyncify.exportCallStack.length) {
          // We just finished unwinding.
          // Be sure to set the state before calling any other functions to avoid
          // possible infinite recursion here (For example in debug pthread builds
          // the dbg() function itself can call back into WebAssembly to get the
          // current pthread_self() pointer).
          Asyncify.state = Asyncify.State.Normal;
          
          // Keep the runtime alive so that a re-wind can be done later.
          runAndAbortIfError(_asyncify_stop_unwind);
          if (typeof Fibers != 'undefined') {
            Fibers.trampoline();
          }
        }
      },
  whenDone() {
        return new Promise((resolve, reject) => {
          Asyncify.asyncPromiseHandlers = { resolve, reject };
        });
      },
  allocateData() {
        // An asyncify data structure has three fields:
        //  0  current stack pos
        //  4  max stack pos
        //  8  id of function at bottom of the call stack (callStackIdToFunc[id] == wasm func)
        //
        // The Asyncify ABI only interprets the first two fields, the rest is for the runtime.
        // We also embed a stack in the same memory region here, right next to the structure.
        // This struct is also defined as asyncify_data_t in emscripten/fiber.h
        var ptr = _malloc(12 + Asyncify.StackSize);
        Asyncify.setDataHeader(ptr, ptr + 12, Asyncify.StackSize);
        Asyncify.setDataRewindFunc(ptr);
        return ptr;
      },
  setDataHeader(ptr, stack, stackSize) {
        HEAPU32[((ptr)>>2)] = stack;
        HEAPU32[(((ptr)+(4))>>2)] = stack + stackSize;
      },
  setDataRewindFunc(ptr) {
        var bottomOfCallStack = Asyncify.exportCallStack[0];
        var rewindId = Asyncify.getCallStackId(bottomOfCallStack);
        HEAP32[(((ptr)+(8))>>2)] = rewindId;
      },
  getDataRewindFunc(ptr) {
        var id = HEAP32[(((ptr)+(8))>>2)];
        var func = Asyncify.callStackIdToFunc.get(id);
        return func;
      },
  doRewind(ptr) {
        var original = Asyncify.getDataRewindFunc(ptr);
        var func = Asyncify.funcWrappers.get(original);
        // Once we have rewound and the stack we no longer need to artificially
        // keep the runtime alive.
        
        return callUserCallback(func);
      },
  handleSleep(startAsync) {
        if (ABORT) return;
        if (Asyncify.state === Asyncify.State.Normal) {
          // Prepare to sleep. Call startAsync, and see what happens:
          // if the code decided to call our callback synchronously,
          // then no async operation was in fact begun, and we don't
          // need to do anything.
          var reachedCallback = false;
          var reachedAfterCallback = false;
          startAsync((handleSleepReturnValue = 0) => {
            if (ABORT) return;
            Asyncify.handleSleepReturnValue = handleSleepReturnValue;
            reachedCallback = true;
            if (!reachedAfterCallback) {
              // We are happening synchronously, so no need for async.
              return;
            }
            Asyncify.state = Asyncify.State.Rewinding;
            runAndAbortIfError(() => _asyncify_start_rewind(Asyncify.currData));
            if (typeof MainLoop != 'undefined' && MainLoop.func) {
              MainLoop.resume();
            }
            var asyncWasmReturnValue, isError = false;
            try {
              asyncWasmReturnValue = Asyncify.doRewind(Asyncify.currData);
            } catch (err) {
              asyncWasmReturnValue = err;
              isError = true;
            }
            // Track whether the return value was handled by any promise handlers.
            var handled = false;
            if (!Asyncify.currData) {
              // All asynchronous execution has finished.
              // `asyncWasmReturnValue` now contains the final
              // return value of the exported async WASM function.
              //
              // Note: `asyncWasmReturnValue` is distinct from
              // `Asyncify.handleSleepReturnValue`.
              // `Asyncify.handleSleepReturnValue` contains the return
              // value of the last C function to have executed
              // `Asyncify.handleSleep()`, whereas `asyncWasmReturnValue`
              // contains the return value of the exported WASM function
              // that may have called C functions that
              // call `Asyncify.handleSleep()`.
              var asyncPromiseHandlers = Asyncify.asyncPromiseHandlers;
              if (asyncPromiseHandlers) {
                Asyncify.asyncPromiseHandlers = null;
                (isError ? asyncPromiseHandlers.reject : asyncPromiseHandlers.resolve)(asyncWasmReturnValue);
                handled = true;
              }
            }
            if (isError && !handled) {
              // If there was an error and it was not handled by now, we have no choice but to
              // rethrow that error into the global scope where it can be caught only by
              // `onerror` or `onunhandledpromiserejection`.
              throw asyncWasmReturnValue;
            }
          });
          reachedAfterCallback = true;
          if (!reachedCallback) {
            // A true async operation was begun; start a sleep.
            Asyncify.state = Asyncify.State.Unwinding;
            // TODO: reuse, don't alloc/free every sleep
            Asyncify.currData = Asyncify.allocateData();
            if (typeof MainLoop != 'undefined' && MainLoop.func) {
              MainLoop.pause();
            }
            runAndAbortIfError(() => _asyncify_start_unwind(Asyncify.currData));
          }
        } else if (Asyncify.state === Asyncify.State.Rewinding) {
          // Stop a resume.
          Asyncify.state = Asyncify.State.Normal;
          runAndAbortIfError(_asyncify_stop_rewind);
          _free(Asyncify.currData);
          Asyncify.currData = null;
          // Call all sleep callbacks now that the sleep-resume is all done.
          Asyncify.sleepCallbacks.forEach(callUserCallback);
        } else {
          abort(`invalid state: ${Asyncify.state}`);
        }
        return Asyncify.handleSleepReturnValue;
      },
  handleAsync:(startAsync) => Asyncify.handleSleep(async (wakeUp) => {
        // TODO: add error handling as a second param when handleSleep implements it.
        wakeUp(await startAsync());
      }),
  };



  
  
  
  
  
  
  
    /**
   * @param {number} ptr
   * @param {number} value
   * @param {string} type
   */
  function setValue(ptr, value, type = 'i8') {
    if (type.endsWith('*')) type = '*';
    switch (type) {
      case 'i1': HEAP8[ptr] = value; break;
      case 'i8': HEAP8[ptr] = value; break;
      case 'i16': HEAP16[((ptr)>>1)] = value; break;
      case 'i32': HEAP32[((ptr)>>2)] = value; break;
      case 'i64': HEAP64[((ptr)>>3)] = BigInt(value); break;
      case 'float': HEAPF32[((ptr)>>2)] = value; break;
      case 'double': HEAPF64[((ptr)>>3)] = value; break;
      case '*': HEAPU32[((ptr)>>2)] = value; break;
      default: abort(`invalid type for setValue: ${type}`);
    }
  }






  var getCFunc = (ident) => {
      var func = Module['_' + ident]; // closure exported function
      return func;
    };
  
  var writeArrayToMemory = (array, buffer) => {
      HEAP8.set(array, buffer);
    };
  
  
  
  
  
  
  
  
    /**
   * @param {string|null=} returnType
   * @param {Array=} argTypes
   * @param {Array=} args
   * @param {Object=} opts
   */
  var ccall = (ident, returnType, argTypes, args, opts) => {
      // For fast lookup of conversion functions
      var toC = {
        'string': (str) => {
          var ret = 0;
          if (str !== null && str !== undefined && str !== 0) { // null string
            ret = stringToUTF8OnStack(str);
          }
          return ret;
        },
        'array': (arr) => {
          var ret = stackAlloc(arr.length);
          writeArrayToMemory(arr, ret);
          return ret;
        }
      };
  
      function convertReturnValue(ret) {
        if (returnType === 'string') {
          return UTF8ToString(ret);
        }
        if (returnType === 'boolean') return Boolean(ret);
        return ret;
      }
  
      var func = getCFunc(ident);
      var cArgs = [];
      var stack = 0;
      if (args) {
        for (var i = 0; i < args.length; i++) {
          var converter = toC[argTypes[i]];
          if (converter) {
            if (!stack) stack = stackSave();
            cArgs[i] = converter(args[i]);
          } else {
            cArgs[i] = args[i];
          }
        }
      }
      // Data for a previous async operation that was in flight before us.
      var previousAsync = Asyncify.currData;
      var ret = func(...cArgs);
      function onDone(ret) {
        runtimeKeepalivePop();
        if (stack) stackRestore(stack);
        return convertReturnValue(ret);
      }
    var asyncMode = opts?.async;
  
      // Keep the runtime alive through all calls. Note that this call might not be
      // async, but for simplicity we push and pop in all calls.
      runtimeKeepalivePush();
      if (Asyncify.currData != previousAsync) {
        // This is a new async operation. The wasm is paused and has unwound its stack.
        // We need to return a Promise that resolves the return value
        // once the stack is rewound and execution finishes.
        return Asyncify.whenDone().then(onDone);
      }
  
      ret = onDone(ret);
      // If this is an async ccall, ensure we return a promise
      if (asyncMode) return Promise.resolve(ret);
      return ret;
    };

  var FS_createPath = (...args) => FS.createPath(...args);



  var FS_unlink = (...args) => FS.unlink(...args);

  var FS_createLazyFile = (...args) => FS.createLazyFile(...args);

  var FS_createDevice = (...args) => FS.createDevice(...args);



  var createContext = Browser.createContext;

  FS.createPreloadedFile = FS_createPreloadedFile;
  FS.preloadFile = FS_preloadFile;
  FS.staticInit();;

      Module['requestAnimationFrame'] = MainLoop.requestAnimationFrame;
      Module['pauseMainLoop'] = MainLoop.pause;
      Module['resumeMainLoop'] = MainLoop.resume;
      MainLoop.init();;
for (let i = 0; i < 32; ++i) tempFixedLengthArray.push(new Array(i));;
var miniTempWebGLFloatBuffersStorage = new Float32Array(288);
  // Create GL_POOL_TEMP_BUFFERS_SIZE+1 temporary buffers, for uploads of size 0 through GL_POOL_TEMP_BUFFERS_SIZE inclusive
  for (/**@suppress{duplicate}*/var i = 0; i <= 288; ++i) {
    miniTempWebGLFloatBuffers[i] = miniTempWebGLFloatBuffersStorage.subarray(0, i);
  };
var miniTempWebGLIntBuffersStorage = new Int32Array(288);
  // Create GL_POOL_TEMP_BUFFERS_SIZE+1 temporary buffers, for uploads of size 0 through GL_POOL_TEMP_BUFFERS_SIZE inclusive
  for (/**@suppress{duplicate}*/var i = 0; i <= 288; ++i) {
    miniTempWebGLIntBuffers[i] = miniTempWebGLIntBuffersStorage.subarray(0, i);
  };
// End JS library code

// include: postlibrary.js
// This file is included after the automatically-generated JS library code
// but before the wasm module is created.

{

  // Begin ATMODULES hooks
  if (Module['noExitRuntime']) noExitRuntime = Module['noExitRuntime'];

if (Module['print']) out = Module['print'];
if (Module['printErr']) err = Module['printErr'];
  // End ATMODULES hooks

  if (Module['arguments']) programArgs = Module['arguments'];
  if (Module['thisProgram']) thisProgram = Module['thisProgram'];

  var preInit = Module['preInit'];
  if (preInit) {
    if (typeof preInit == 'function') Module['preInit'] = preInit = [preInit];
    // Written as a loop so that preInit functions that themselves add more
    // preInit functions.  Is this actually needed?
    while (preInit.length > 0) {
      preInit.shift()();
    }
  }
}

// Begin runtime exports
  Module['callMain'] = callMain;
  Module['addRunDependency'] = addRunDependency;
  Module['removeRunDependency'] = removeRunDependency;
  Module['ccall'] = ccall;
  Module['createContext'] = createContext;
  Module['FS_preloadFile'] = FS_preloadFile;
  Module['FS_unlink'] = FS_unlink;
  Module['FS_createPath'] = FS_createPath;
  Module['FS_createDevice'] = FS_createDevice;
  Module['FS'] = FS;
  Module['FS_createDataFile'] = FS_createDataFile;
  Module['FS_createLazyFile'] = FS_createLazyFile;
  // End runtime exports
  // Begin JS library exports
  // End JS library exports

// end include: postlibrary.js

var ASM_CONSTS = {
  1150252: () => { if (typeof window !== 'undefined' && window.__colOnScriptDone) window.__colOnScriptDone(); },  
 1150347: () => { if (typeof window !== 'undefined' && window.__colOnScriptDone) window.__colOnScriptDone(); },  
 1150442: ($0) => { if (typeof window !== 'undefined' && window.__colOnInput) window.__colOnInput(UTF8ToString($0)); },  
 1150543: ($0, $1, $2, $3) => { if (typeof window !== 'undefined' && window.__colOnMeta) window.__colOnMeta($0, $1, $2, $3); },  
 1150640: ($0) => { var str = UTF8ToString($0) + '\n\n' + 'Abort/Retry/Ignore/AlwaysIgnore? [ariA] :'; var reply = window.prompt(str, "i"); if (reply === null) { reply = "i"; } return reply.length === 1 ? reply.charCodeAt(0) : -1; },  
 1150855: () => { if (typeof(AudioContext) !== 'undefined') { return true; } else if (typeof(webkitAudioContext) !== 'undefined') { return true; } return false; },  
 1151002: () => { if ((typeof(navigator.mediaDevices) !== 'undefined') && (typeof(navigator.mediaDevices.getUserMedia) !== 'undefined')) { return true; } else if (typeof(navigator.webkitGetUserMedia) !== 'undefined') { return true; } return false; },  
 1151236: ($0) => { if(typeof(Module['SDL2']) === 'undefined') { Module['SDL2'] = {}; } var SDL2 = Module['SDL2']; if (!$0) { SDL2.audio = {}; } else { SDL2.capture = {}; } if (!SDL2.audioContext) { if (typeof(AudioContext) !== 'undefined') { SDL2.audioContext = new AudioContext(); } else if (typeof(webkitAudioContext) !== 'undefined') { SDL2.audioContext = new webkitAudioContext(); } if (SDL2.audioContext) { if ((typeof navigator.userActivation) === 'undefined') { autoResumeAudioContext(SDL2.audioContext); } } } return SDL2.audioContext === undefined ? -1 : 0; },  
 1151788: () => { var SDL2 = Module['SDL2']; return SDL2.audioContext.sampleRate; },  
 1151856: ($0, $1, $2, $3) => { var SDL2 = Module['SDL2']; var have_microphone = function(stream) { if (SDL2.capture.silenceTimer !== undefined) { clearInterval(SDL2.capture.silenceTimer); SDL2.capture.silenceTimer = undefined; SDL2.capture.silenceBuffer = undefined } SDL2.capture.mediaStreamNode = SDL2.audioContext.createMediaStreamSource(stream); SDL2.capture.scriptProcessorNode = SDL2.audioContext.createScriptProcessor($1, $0, 1); SDL2.capture.scriptProcessorNode.onaudioprocess = function(audioProcessingEvent) { if ((SDL2 === undefined) || (SDL2.capture === undefined)) { return; } audioProcessingEvent.outputBuffer.getChannelData(0).fill(0.0); SDL2.capture.currentCaptureBuffer = audioProcessingEvent.inputBuffer; dynCall('vp', $2, [$3]); }; SDL2.capture.mediaStreamNode.connect(SDL2.capture.scriptProcessorNode); SDL2.capture.scriptProcessorNode.connect(SDL2.audioContext.destination); SDL2.capture.stream = stream; }; var no_microphone = function(error) { }; SDL2.capture.silenceBuffer = SDL2.audioContext.createBuffer($0, $1, SDL2.audioContext.sampleRate); SDL2.capture.silenceBuffer.getChannelData(0).fill(0.0); var silence_callback = function() { SDL2.capture.currentCaptureBuffer = SDL2.capture.silenceBuffer; dynCall('vp', $2, [$3]); }; SDL2.capture.silenceTimer = setInterval(silence_callback, ($1 / SDL2.audioContext.sampleRate) * 1000); if ((navigator.mediaDevices !== undefined) && (navigator.mediaDevices.getUserMedia !== undefined)) { navigator.mediaDevices.getUserMedia({ audio: true, video: false }).then(have_microphone).catch(no_microphone); } else if (navigator.webkitGetUserMedia !== undefined) { navigator.webkitGetUserMedia({ audio: true, video: false }, have_microphone, no_microphone); } },  
 1153549: ($0, $1, $2, $3) => { var SDL2 = Module['SDL2']; SDL2.audio.scriptProcessorNode = SDL2.audioContext['createScriptProcessor']($1, 0, $0); SDL2.audio.scriptProcessorNode['onaudioprocess'] = function (e) { if ((SDL2 === undefined) || (SDL2.audio === undefined)) { return; } if (SDL2.audio.silenceTimer !== undefined) { clearInterval(SDL2.audio.silenceTimer); SDL2.audio.silenceTimer = undefined; SDL2.audio.silenceBuffer = undefined; } SDL2.audio.currentOutputBuffer = e['outputBuffer']; dynCall('vp', $2, [$3]); }; SDL2.audio.scriptProcessorNode['connect'](SDL2.audioContext['destination']); if (SDL2.audioContext.state === 'suspended') { SDL2.audio.silenceBuffer = SDL2.audioContext.createBuffer($0, $1, SDL2.audioContext.sampleRate); SDL2.audio.silenceBuffer.getChannelData(0).fill(0.0); var silence_callback = function() { if ((typeof navigator.userActivation) !== 'undefined') { if (navigator.userActivation.hasBeenActive) { SDL2.audioContext.resume(); } } SDL2.audio.currentOutputBuffer = SDL2.audio.silenceBuffer; dynCall('vp', $2, [$3]); SDL2.audio.currentOutputBuffer = undefined; }; SDL2.audio.silenceTimer = setInterval(silence_callback, ($1 / SDL2.audioContext.sampleRate) * 1000); } },  
 1154724: ($0, $1) => { var SDL2 = Module['SDL2']; var numChannels = SDL2.capture.currentCaptureBuffer.numberOfChannels; for (var c = 0; c < numChannels; ++c) { var channelData = SDL2.capture.currentCaptureBuffer.getChannelData(c); if (channelData.length != $1) { throw 'Web Audio capture buffer length mismatch! Destination size: ' + channelData.length + ' samples vs expected ' + $1 + ' samples!'; } if (numChannels == 1) { for (var j = 0; j < $1; ++j) { setValue($0 + (j * 4), channelData[j], 'float'); } } else { for (var j = 0; j < $1; ++j) { setValue($0 + (((j * numChannels) + c) * 4), channelData[j], 'float'); } } } },  
 1155329: ($0, $1) => { var SDL2 = Module['SDL2']; var buf = $0 >>> 2; var numChannels = SDL2.audio.currentOutputBuffer['numberOfChannels']; for (var c = 0; c < numChannels; ++c) { var channelData = SDL2.audio.currentOutputBuffer['getChannelData'](c); if (channelData.length != $1) { throw 'Web Audio output buffer length mismatch! Destination size: ' + channelData.length + ' samples vs expected ' + $1 + ' samples!'; } for (var j = 0; j < $1; ++j) { channelData[j] = HEAPF32[buf + (j*numChannels + c)]; } } },  
 1155818: ($0) => { var SDL2 = Module['SDL2']; if ($0) { if (SDL2.capture.silenceTimer !== undefined) { clearInterval(SDL2.capture.silenceTimer); } if (SDL2.capture.stream !== undefined) { var tracks = SDL2.capture.stream.getAudioTracks(); for (var i = 0; i < tracks.length; i++) { SDL2.capture.stream.removeTrack(tracks[i]); } } if (SDL2.capture.scriptProcessorNode !== undefined) { SDL2.capture.scriptProcessorNode.onaudioprocess = function(audioProcessingEvent) {}; SDL2.capture.scriptProcessorNode.disconnect(); } if (SDL2.capture.mediaStreamNode !== undefined) { SDL2.capture.mediaStreamNode.disconnect(); } SDL2.capture = undefined; } else { if (SDL2.audio.scriptProcessorNode != undefined) { SDL2.audio.scriptProcessorNode.disconnect(); } if (SDL2.audio.silenceTimer !== undefined) { clearInterval(SDL2.audio.silenceTimer); } SDL2.audio = undefined; } if ((SDL2.audioContext !== undefined) && (SDL2.audio === undefined) && (SDL2.capture === undefined)) { SDL2.audioContext.close(); SDL2.audioContext = undefined; } },  
 1156824: ($0, $1, $2) => { var w = $0; var h = $1; var pixels = $2; if (!Module['SDL2']) Module['SDL2'] = {}; var SDL2 = Module['SDL2']; if (SDL2.ctxCanvas !== Module['canvas']) { SDL2.ctx = Browser.createContext(Module['canvas'], false, true); SDL2.ctxCanvas = Module['canvas']; } if (SDL2.w !== w || SDL2.h !== h || SDL2.imageCtx !== SDL2.ctx) { SDL2.image = SDL2.ctx.createImageData(w, h); SDL2.w = w; SDL2.h = h; SDL2.imageCtx = SDL2.ctx; } var data = SDL2.image.data; var src = pixels / 4; var dst = 0; var num; if (typeof CanvasPixelArray !== 'undefined' && data instanceof CanvasPixelArray) { num = data.length; while (dst < num) { var val = HEAP32[src]; data[dst ] = val & 0xff; data[dst+1] = (val >> 8) & 0xff; data[dst+2] = (val >> 16) & 0xff; data[dst+3] = 0xff; src++; dst += 4; } } else { if (SDL2.data32Data !== data) { SDL2.data32 = new Int32Array(data.buffer); SDL2.data8 = new Uint8Array(data.buffer); SDL2.data32Data = data; } var data32 = SDL2.data32; num = data32.length; data32.set(HEAP32.subarray(src, src + num)); var data8 = SDL2.data8; var i = 3; var j = i + 4*num; if (num % 8 == 0) { while (i < j) { data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; data8[i] = 0xff; i = i + 4 | 0; } } else { while (i < j) { data8[i] = 0xff; i = i + 4 | 0; } } } SDL2.ctx.putImageData(SDL2.image, 0, 0); },  
 1158290: ($0, $1, $2, $3, $4) => { var w = $0; var h = $1; var hot_x = $2; var hot_y = $3; var pixels = $4; var canvas = document.createElement("canvas"); canvas.width = w; canvas.height = h; var ctx = canvas.getContext("2d"); var image = ctx.createImageData(w, h); var data = image.data; var src = pixels / 4; var dst = 0; var num; if (typeof CanvasPixelArray !== 'undefined' && data instanceof CanvasPixelArray) { num = data.length; while (dst < num) { var val = HEAP32[src]; data[dst ] = val & 0xff; data[dst+1] = (val >> 8) & 0xff; data[dst+2] = (val >> 16) & 0xff; data[dst+3] = (val >> 24) & 0xff; src++; dst += 4; } } else { var data32 = new Int32Array(data.buffer); num = data32.length; data32.set(HEAP32.subarray(src, src + num)); } ctx.putImageData(image, 0, 0); var url = hot_x === 0 && hot_y === 0 ? "url(" + canvas.toDataURL() + "), auto" : "url(" + canvas.toDataURL() + ") " + hot_x + " " + hot_y + ", auto"; var urlBuf = _malloc(url.length + 1); stringToUTF8(url, urlBuf, url.length + 1); return urlBuf; },  
 1159278: ($0) => { if (Module['canvas']) { Module['canvas'].style['cursor'] = UTF8ToString($0); } },  
 1159361: () => { if (Module['canvas']) { Module['canvas'].style['cursor'] = 'none'; } },  
 1159430: () => { return window.innerWidth; },  
 1159460: () => { return window.innerHeight; }
};

// Imports from the Wasm binary.
var _free,
  _native39_set_broadcast,
  _native39_set_spectator,
  _native39_set_key_delay,
  _native39_set_sim_speed,
  _native39_set_instant_load_slot,
  _native39_inject_token,
  _main,
  _malloc,
  _native39_set_muted,
  _native39_reset_music,
  __emscripten_timeout,
  __emscripten_stack_restore,
  __emscripten_stack_alloc,
  _emscripten_stack_get_current,
  dynCall_v,
  dynCall_iii,
  dynCall_vi,
  dynCall_viii,
  dynCall_ii,
  dynCall_iiii,
  dynCall_vii,
  dynCall_iiiiii,
  dynCall_viiii,
  dynCall_viiiii,
  dynCall_iiiii,
  dynCall_iiiiiiii,
  dynCall_iiiiiiiiii,
  dynCall_iiiiiiiiiiiiiiff,
  dynCall_iiiiiiiii,
  dynCall_viiiiiii,
  dynCall_viiiiiiiiiii,
  dynCall_iiiiiidiiff,
  dynCall_ji,
  dynCall_jiji,
  dynCall_i,
  dynCall_vffff,
  dynCall_vf,
  dynCall_viiiiiiii,
  dynCall_viiiiiiiii,
  dynCall_vff,
  dynCall_vfi,
  dynCall_viif,
  dynCall_vif,
  dynCall_viff,
  dynCall_vifff,
  dynCall_viffff,
  dynCall_viiiiii,
  dynCall_vfff,
  dynCall_iidiiiii,
  _asyncify_start_unwind,
  _asyncify_stop_unwind,
  _asyncify_start_rewind,
  _asyncify_stop_rewind,
  memory,
  _g_dos_ds,
  __indirect_function_table,
  _crt_streams,
  _crt_buffer_info,
  _crt_dos_handle_limit,
  _crt_handle_flags,
  _view_nation,
  _seg004_vga_framebuffer,
  _Colony,
  _Nation,
  _NativeNation,
  _Ovl01ProfessionName,
  _Ovl01UnitRow,
  _Ovl01UnitTypeDesc,
  _Player,
  _Tribe,
  _Unit,
  _UnitTypeProps,
  _action_names,
  _active_nation,
  _active_nation_word,
  _active_palette_offset,
  _active_palette_segment,
  _active_unit,
  _active_unit_render_state,
  _adjacent_owner,
  _allocation_callback_active,
  _allocation_callback_address,
  _allocation_failed,
  _alternate_bombard_sprite,
  _alternate_profession_format,
  _ambush_label,
  _artillery_open_label,
  _artillery_raid_label,
  _atexit_handler_count,
  _atexit_pending_flag,
  _attack_bonus_label,
  _attitude_names,
  _attitudinal_names,
  _audio_enabled,
  _audio_paused,
  _autumn,
  _background_height,
  _background_offset,
  _background_segment,
  _background_stride,
  _base_firepower_by_side,
  _best_adjacent_x,
  _best_adjacent_y,
  _bios_video_mode,
  _bombard_label,
  _bombard_sprite,
  _build_date_text,
  _build_version_text,
  _building_cargo_map,
  _building_category_slots,
  _building_hammer_cost_at_offset,
  _building_name_id_at_offset,
  _building_type_table,
  _buildingrecord_cargo_map_index_at_offset,
  _buildingrecord_minimum_population_at_offset,
  _buildingrecord_next_flag_at_offset,
  _buildingrecord_prerequisite_flag_at_offset,
  _buildingrecord_tool_cost_base_at_offset,
  _buildingrecord_unclassified_code_02_at_offset,
  _cap_table,
  _capital_label,
  _cargo_building_map,
  _cargo_label,
  _cargo_name_table,
  _cargo_price_bytes,
  _cargo_resource_names,
  _census_active_attack_strength,
  _census_alive_count,
  _census_armed_ship_count,
  _census_colonist_count,
  _census_colony_population_clamped,
  _census_flag_b,
  _census_flag_c,
  _census_owned_colonies,
  _census_royal_credit,
  _census_ship_capacity,
  _census_ship_count,
  _census_threshold,
  _census_total_attack_words,
  _census_unit_type_counts,
  _cheat_options_byte,
  _city_search_key,
  _city_search_section,
  _city_search_text,
  _class_name_id_at_offset,
  _class_value_at_offset,
  _coarse_land_edges,
  _coarse_scores,
  _coarse_sea_edges,
  _coast_quadrants,
  _colony_array,
  _colony_count,
  _colony_iteration_cursor,
  _colony_label,
  _colony_message_names,
  _colony_misc_names,
  _colony_nation_by_offset,
  _colony_render_mode,
  _colony_ship_type,
  _colony_title_names,
  _colony_work_slot_count_by_tier,
  _colony_x_coords,
  _colony_y_coords,
  _combat_analysis_options,
  _combat_analysis_title,
  _combat_extra_flags_bytes,
  _combat_flags_bytes,
  _comparison_foreground,
  _comparison_surface,
  _comparison_surface_offset,
  _comparison_surface_segment,
  _comparison_value_color,
  _conventional_free_bytes_high,
  _conventional_free_bytes_low,
  _conventional_initial_free_high,
  _conventional_initial_free_low,
  _conventional_initialized,
  _conventional_low_water,
  _conventional_low_water_high,
  _conventional_low_water_low,
  _country_flags,
  _crt_device_hook_signature,
  _crt_dos_error_byte,
  _crt_dos_major_version,
  _crt_environment_vector_offset,
  _crt_errno_word,
  _crt_random_state_hi,
  _crt_random_state_lo,
  _crt_stream_counter,
  _current_colony_flag_id,
  _current_colony_id,
  _current_colony_id_plus4,
  _current_colony_row_ptr,
  _current_features,
  _current_terrain,
  _current_tick,
  _current_tile_x,
  _current_tile_y,
  _current_visibility,
  _cursor_blink_deadline,
  _cursor_button_mask,
  _cursor_game_mode,
  _cursor_hide_entry_offset,
  _cursor_nibble_0590,
  _cursor_nibble_0592,
  _cursor_restore_entry_offset,
  _cursor_save_entry_offset,
  _cursor_show_entry_offset,
  _cursor_tile_x,
  _cursor_tile_y,
  _cursor_update_entry_offset,
  _custom_map_flag,
  _debug_file_91d,
  _debug_memory_arena,
  _debug_memory_dialog,
  _debug_memory_file,
  _debug_memory_section,
  _debug_memory_stack,
  _debug_options_file,
  _debug_options_section,
  _debug_reveal,
  _debug_section_922,
  _decimal_zero_padding,
  _default_nation_name,
  _defender_modifier_low,
  _dialog_active_portrait,
  _dialog_background_available,
  _dialog_buffer_mode,
  _dialog_character_class,
  _dialog_choice_mask,
  _dialog_choice_prefix,
  _dialog_color_resource_name,
  _dialog_default_background_alt_color_low,
  _dialog_default_background_color_low,
  _dialog_default_colors,
  _dialog_default_font_geometry,
  _dialog_default_x,
  _dialog_default_y__ds_0833,
  _dialog_default_y__ds_1F5A,
  _dialog_directive_choices_a,
  _dialog_directive_choices_b,
  _dialog_directive_default,
  _dialog_directive_disable_choices,
  _dialog_directive_layout,
  _dialog_directive_limit,
  _dialog_directive_surface,
  _dialog_directive_text,
  _dialog_directive_x,
  _dialog_directive_y,
  _dialog_display_flags,
  _dialog_display_flags_word,
  _dialog_font_kind,
  _dialog_font_offset__ds_1F6C,
  _dialog_footer_color,
  _dialog_footer_type,
  _dialog_frame_border_color,
  _dialog_frame_light_color,
  _dialog_frame_shadow_color,
  _dialog_game_section,
  _dialog_help_requested,
  _dialog_hex_padding,
  _dialog_input_cursor_suffix,
  _dialog_input_suffix,
  _dialog_input_width_sample,
  _dialog_key_colonyoptions_a6d,
  _dialog_key_dosyes_b8b,
  _dialog_key_europenotleave_97b,
  _dialog_key_europenotleave_a1e,
  _dialog_key_gameoptions_a61,
  _dialog_key_nocity_a5a,
  _dialog_key_override_active,
  _dialog_key_override_extra,
  _dialog_key_soundoptions_a7b,
  _dialog_key_suredisband_a01,
  _dialog_key_suredisband_a0d,
  _dialog_key_toomanycolonies_9e5,
  _dialog_king_animation,
  _dialog_king_deadline,
  _dialog_king_frame,
  _dialog_literal_percent,
  _dialog_markup_chars,
  _dialog_mouse_button_held,
  _dialog_mouse_clicked,
  _dialog_mouse_enabled,
  _dialog_mouse_right_button,
  _dialog_mouse_visible,
  _dialog_mouse_x,
  _dialog_mouse_y,
  _dialog_number_values,
  _dialog_numeric_default_text,
  _dialog_numeric_widget,
  _dialog_palette_mode,
  _dialog_palette_pending,
  _dialog_palette_redirect_offset,
  _dialog_palette_redirect_segment,
  _dialog_placeholder_country,
  _dialog_placeholder_hex,
  _dialog_placeholder_number,
  _dialog_placeholder_string,
  _dialog_placeholder_year,
  _dialog_portrait_animation_suffix,
  _dialog_primary_context,
  _dialog_primary_context_low,
  _dialog_render_mode,
  _dialog_restore_suppressed,
  _dialog_saved_surface,
  _dialog_secondary_context,
  _dialog_source,
  _dialog_source_kind,
  _dialog_special_mode,
  _dialog_string_slots,
  _dialog_surface_handle,
  _dialog_surface_handle_high,
  _dialog_surface_handle_low,
  _dialog_surface_height,
  _dialog_surface_offset,
  _dialog_surface_segment,
  _dialog_surface_stride,
  _dialog_tertiary_context,
  _dialog_text_filename,
  _dialog_timed_exit,
  _dialog_unit_hint_pending,
  _dialog_word_separator,
  _difficulty,
  _difficulty_format_bytes,
  _difficulty_names,
  _display_lookup_a_primary,
  _display_lookup_a_secondary,
  _display_lookup_b_primary,
  _display_lookup_b_secondary,
  _display_lookup_primary_index,
  _display_lookup_secondary_index,
  _drake_label,
  _draw_origin_x,
  _draw_origin_y,
  _draw_rect_bottom,
  _draw_rect_left,
  _draw_rect_right,
  _draw_rect_top,
  _driver_setup_flag,
  _ds_832e_word,
  _ds_853e_word,
  _ds_8540_word,
  _europe_label_names,
  _extended_free_bytes_high,
  _extended_free_bytes_low,
  _extended_initial_free_high,
  _extended_initial_free_low,
  _extended_initialized,
  _extended_low_water,
  _extended_low_water_high,
  _extended_low_water_low,
  _extra_game_flags,
  _father_category_names,
  _father_first_nation,
  _father_name_id_at_offset,
  _father_names_by_offset,
  _father_owners,
  _fatigue_label,
  _feature_cursor_offset,
  _feature_cursor_segment,
  _feature_layer_offset,
  _feature_layer_segment,
  _field_fishing_yield,
  _fleet_count_a_by_offset,
  _fleet_count_b_by_offset,
  _foreign_force_counts,
  _fortified_label,
  _founding_fathers,
  _game_active_word,
  _game_options_low_byte,
  _game_random_seed,
  _game_year,
  _gfx_clip_bottom,
  _gfx_clip_left,
  _gfx_clip_right,
  _gfx_clip_top,
  _grid_offset_x,
  _grid_offset_y,
  _head_base,
  _hide_resources,
  _hint_flags,
  _home_port_names,
  _independence_ally,
  _indianforest_key,
  _indianforest_msg_951,
  _indianroad_key,
  _indianroad_msg_96f,
  _info_resource_names,
  _intro_display_restore,
  _intro_style_accent,
  _intro_style_background,
  _intro_style_border,
  _intro_style_primary,
  _intro_style_secondary,
  _intro_text_bottom,
  _intro_text_right,
  _intro_text_width,
  _intro_text_x,
  _intro_text_y,
  _king_portrait_key,
  _land_neighbor_count,
  _land_neighbor_mask,
  _last_save_filename,
  _level_name_a_at_offset,
  _level_name_b_at_offset,
  _level_name_c_at_offset,
  _load_error_key,
  _load_good_key,
  _load_not_key,
  _load_old_key,
  _load_size_key,
  _local_map_layers,
  _local_scores,
  _map_animation_x,
  _map_animation_y,
  _map_buffer_height,
  _map_buffer_width,
  _map_dirty_flag,
  _map_generation_error_code,
  _map_layer_bytes_high,
  _map_layer_bytes_low,
  _map_margin,
  _map_mask_layer_offset,
  _map_mask_layer_segment,
  _map_pixel_height,
  _map_pixel_width,
  _map_scale,
  _map_size_x,
  _map_size_y,
  _map_surface,
  _map_terrain_layer_offset,
  _map_terrain_layer_segment,
  _map_visitor_layer_offset,
  _map_visitor_layer_segment,
  _map_zoom,
  _map_zoom_byte,
  _mayor_portrait_key,
  _memory_request_bytes,
  _menu_dialog_offset,
  _menu_dialog_segment,
  _menu_font_offset,
  _menu_font_segment,
  _menu_separator_a2,
  _menu_separator_a3,
  _mercenary_force_counts,
  _mercenary_nation,
  _minimap_colors,
  _minimap_left,
  _minimap_palette_bank1,
  _minimap_palette_bank2,
  _minimap_surface,
  _minimap_top,
  _misc_resource_names,
  _mission_names,
  _mission_notification_descriptor,
  _mission_portrait_key,
  _mouse_any_event,
  _mouse_button_selector,
  _mouse_button_state,
  _mouse_capture_busy,
  _mouse_click_event,
  _mouse_deferred_dirty,
  _mouse_deferred_mode,
  _mouse_enabled,
  _mouse_input_changed,
  _mouse_new_press,
  _mouse_pressed_latch,
  _mouse_previous_buttons,
  _mouse_sample_tick,
  _mouse_x,
  _mouse_y,
  _music_change_pending,
  _music_key_a92,
  _music_key_aa3,
  _music_key_ab0,
  _music_next_era,
  _music_tempo,
  _music_tick_flag,
  _music_track,
  _muskets_label,
  _nation_abbreviation_names,
  _nation_adjective_ids,
  _nation_attack_total_by_offset,
  _nation_avg_colony_pop_by_offset,
  _nation_colors,
  _nation_display_words,
  _nation_flags_by_offset,
  _nation_intro_key,
  _nation_leader_key,
  _nation_multi_key,
  _nation_multi_select_mask,
  _nation_name_ids,
  _nation_names_2ba2,
  _nation_peace_timer,
  _nation_personality_at_offset,
  _nation_personality_second_at_offset,
  _nation_personality_third_at_offset,
  _nation_rebel_pct_by_offset,
  _nation_status_byte,
  _nation_view_records,
  _native_flags_by_offset,
  _native_portrait_key,
  _native_tech_level_by_offset,
  _nearest_colony_distance,
  _neighbor_dx4,
  _neighbor_dx8,
  _neighbor_dy4,
  _neighbor_dy8,
  _neighbor_max,
  _neighbor_min,
  _nibble_table_base,
  _normalized_terrain,
  _numeric_prefix_char_class,
  _occupation_building_chain_slot,
  _ocean_event_flag,
  _opening_display_rows,
  _opening_display_stride,
  _order_active_nation,
  _order_hotkeys,
  _order_names,
  _ov25_allocation_high,
  _ov25_allocation_low,
  _ov25_area,
  _ov25_area_high,
  _ov25_area_low,
  _ov25_artwork,
  _ov25_colon_customization,
  _ov25_colon_difficulty,
  _ov25_colon_nation,
  _ov25_config_filename,
  _ov25_config_read_mode,
  _ov25_config_words,
  _ov25_ctype,
  _ov25_custom_choice_ids,
  _ov25_custom_choices,
  _ov25_custom_title_ids,
  _ov25_customize_asset,
  _ov25_customize_heading,
  _ov25_default_exe,
  _ov25_difficulty_asset,
  _ov25_difficulty_description_ids,
  _ov25_difficulty_dialog,
  _ov25_difficulty_heading_ids,
  _ov25_difficulty_title_ids,
  _ov25_dimensions,
  _ov25_env_multi,
  _ov25_env_name,
  _ov25_exit_format,
  _ov25_exit_value,
  _ov25_game_dialog,
  _ov25_large_map,
  _ov25_layer_handle_words,
  _ov25_layer_height,
  _ov25_layer_width,
  _ov25_locale_path,
  _ov25_map_error,
  _ov25_map_filename,
  _ov25_map_layers,
  _ov25_map_probe_mode,
  _ov25_map_read_mode,
  _ov25_map_skip_file,
  _ov25_map_version,
  _ov25_map_write_mode,
  _ov25_menu_cursor,
  _ov25_multi_nations,
  _ov25_nation_colors,
  _ov25_nation_count_setting,
  _ov25_nation_description_ids,
  _ov25_nation_dialog,
  _ov25_nation_heading_ids,
  _ov25_nation_title_ids,
  _ov25_nations_asset,
  _ov25_option_d_byte,
  _ov25_option_d_word,
  _ov25_option_l,
  _ov25_option_m,
  _ov25_option_o,
  _ov25_option_p,
  _ov25_option_prefixes,
  _ov25_option_v,
  _ov25_option_z,
  _ov25_path_buffer,
  _ov25_prompt_id,
  _ov25_runtime_slot_char,
  _ov25_screen,
  _ov25_startup_flag,
  _ov25_startup_pending,
  _overboard_key,
  _overflow_table,
  _ovl01_active_nation_word,
  _ovl01_alt_tap_armed,
  _ovl01_audio_option_3,
  _ovl01_cheat_key_stage,
  _ovl01_colony_options_hi,
  _ovl01_colony_options_lo,
  _ovl01_colony_options_word,
  _ovl01_ctype_flags,
  _ovl01_current_colony_plus4,
  _ovl01_current_village_index,
  _ovl01_cursor_sprite_hi,
  _ovl01_cursor_sprite_lo,
  _ovl01_cursor_visible,
  _ovl01_debug_ai_only_file,
  _ovl01_debug_ai_only_section,
  _ovl01_debug_europe_file,
  _ovl01_debug_europe_section,
  _ovl01_debug_human_file,
  _ovl01_debug_human_section,
  _ovl01_debug_indep_file,
  _ovl01_debug_indep_section,
  _ovl01_debug_marker_color,
  _ovl01_debug_marker_value,
  _ovl01_debug_marker_x,
  _ovl01_debug_marker_y,
  _ovl01_debug_memory_heap_hi,
  _ovl01_debug_memory_heap_lo,
  _ovl01_debug_memory_work_hi,
  _ovl01_debug_memory_work_lo,
  _ovl01_debug_option_mask,
  _ovl01_debug_owner_file,
  _ovl01_debug_owner_section,
  _ovl01_debug_owner_war_file,
  _ovl01_debug_owner_war_section,
  _ovl01_debug_report_file,
  _ovl01_debug_report_section,
  _ovl01_debug_reveal_all,
  _ovl01_debug_reveal_file,
  _ovl01_debug_reveal_nation,
  _ovl01_debug_reveal_section,
  _ovl01_debug_ship_file,
  _ovl01_debug_ship_section,
  _ovl01_debug_sound_file,
  _ovl01_debug_sound_id,
  _ovl01_debug_sound_section,
  _ovl01_debug_unit_file,
  _ovl01_debug_unit_section,
  _ovl01_debug_unit_war_file,
  _ovl01_debug_unit_war_section,
  _ovl01_dialog_input_buf,
  _ovl01_dialog_theme_ptr_hi,
  _ovl01_dialog_theme_ptr_lo,
  _ovl01_dialog_tribe_context,
  _ovl01_drag_move_active,
  _ovl01_end_of_turn_flag,
  _ovl01_had_active_unit_this_turn,
  _ovl01_heap_mark_27b2,
  _ovl01_key_europe_war_block,
  _ovl01_key_handled,
  _ovl01_key_landho,
  _ovl01_key_pick_route,
  _ovl01_key_quit_confirm,
  _ovl01_key_retire_confirm,
  _ovl01_last_key,
  _ovl01_map_pixel_height,
  _ovl01_map_pixel_width,
  _ovl01_minimap_origin_x,
  _ovl01_minimap_origin_y,
  _ovl01_mouse_hover_region,
  _ovl01_mouse_press_region,
  _ovl01_mouse_press_tick,
  _ovl01_nation_region_table,
  _ovl01_options_hi,
  _ovl01_options_lo,
  _ovl01_palette_cycling_disabled,
  _ovl01_quit_to_title_flag,
  _ovl01_rebel_percent_word,
  _ovl01_region_flags,
  _ovl01_region_tile_counts,
  _ovl01_scroll_page_step,
  _ovl01_scroll_x_tile,
  _ovl01_scroll_y_tile,
  _ovl01_str_close_paren,
  _ovl01_str_id_cancel,
  _ovl01_str_id_free_colonist,
  _ovl01_str_id_specialist,
  _ovl01_str_open_paren,
  _ovl01_tile_shift,
  _ovl01_tutorial_flags_0,
  _ovl01_tutorial_flags_1,
  _ovl01_tutorial_flags_6,
  _ovl01_tutorial_flags_7,
  _ovl01_unit_count,
  _ovl01_unit_flash_enabled,
  _ovl01_unit_sprite_sheet_hi,
  _ovl01_unit_sprite_sheet_lo,
  _ovl01_view_nation_word,
  _ovl01_viewport_origin_x,
  _ovl01_viewport_origin_y,
  _ovl01_zoom_level,
  _ovl02_action_treasury_bytes,
  _ovl02_build_refresh,
  _ovl02_byte_0337,
  _ovl02_byte_0339,
  _ovl02_byte_5384,
  _ovl02_colony_option,
  _ovl02_colony_rank_table_9870,
  _ovl02_comma_0ba7,
  _ovl02_comma_0ba9,
  _ovl02_comma_0bab,
  _ovl02_cra_name_res_2dc0,
  _ovl02_cra_prof_names_8ea2,
  _ovl02_cra_village_8d4c,
  _ovl02_data_0c8d,
  _ovl02_data_0c99,
  _ovl02_data_0cd6,
  _ovl02_data_0d3d,
  _ovl02_data_0d47,
  _ovl02_data_9820,
  _ovl02_dialog_key_tutorial16,
  _ovl02_dialog_str_1_9d12,
  _ovl02_ds_0070_word,
  _ovl02_ds_0174_word,
  _ovl02_ds_0176_word,
  _ovl02_ds_017c_word,
  _ovl02_ds_017e_word,
  _ovl02_ds_024b_byte,
  _ovl02_ds_032e_word,
  _ovl02_ds_0330_word,
  _ovl02_ds_0332_word,
  _ovl02_ds_0334_word,
  _ovl02_ds_0338_byte,
  _ovl02_ds_033a_byte,
  _ovl02_ds_0342_word,
  _ovl02_ds_0344_word,
  _ovl02_ds_0348_word,
  _ovl02_ds_034a_word,
  _ovl02_ds_034e_word,
  _ovl02_ds_035c_word,
  _ovl02_ds_0828_byte,
  _ovl02_ds_0835_byte,
  _ovl02_ds_083e_word,
  _ovl02_ds_0840_word,
  _ovl02_ds_0842_word,
  _ovl02_ds_0844_word,
  _ovl02_ds_0890_word,
  _ovl02_ds_089e_word,
  _ovl02_ds_08a0_word,
  _ovl02_ds_0b98_word,
  _ovl02_ds_0b9a_byte,
  _ovl02_ds_0b9b_byte,
  _ovl02_ds_0b9c_byte,
  _ovl02_ds_0b9d_byte,
  _ovl02_ds_0b9e_byte,
  _ovl02_ds_0b9f_byte,
  _ovl02_ds_0d04_word,
  _ovl02_ds_1f5c_word,
  _ovl02_ds_1f66_word,
  _ovl02_ds_1f68_word,
  _ovl02_ds_5380_byte,
  _ovl02_ds_5382_byte,
  _ovl02_ds_5383_byte,
  _ovl02_ds_5386_byte,
  _ovl02_ds_5387_byte,
  _ovl02_ds_53c2_word,
  _ovl02_ds_8d56_word,
  _ovl02_ds_8d58_word,
  _ovl02_ds_8d5e_word,
  _ovl02_ds_8d60_word,
  _ovl02_ds_8d7c_byte,
  _ovl02_ds_8d7e_byte,
  _ovl02_ds_8d7e_word,
  _ovl02_ds_9cb0_word,
  _ovl02_ds_9cb2_word,
  _ovl02_ds_9cb4_word,
  _ovl02_ds_9cb6_word,
  _ovl02_ds_9cc8_word,
  _ovl02_ds_a88a_byte,
  _ovl02_ds_a88b_byte,
  _ovl02_ds_a88c_byte,
  _ovl02_ds_a88d_byte,
  _ovl02_ds_a88e_byte,
  _ovl02_ds_a88f_byte,
  _ovl02_ds_a890_byte,
  _ovl02_message_choice,
  _ovl02_message_context_a,
  _ovl02_message_context_b,
  _ovl02_message_context_pending,
  _ovl02_nation_field_5a_8862,
  _ovl02_nation_tax_8809,
  _ovl02_notice_text_ids,
  _ovl02_panel_mode,
  _ovl02_player_control_543f,
  _ovl02_profession_fmt_8ea4,
  _ovl02_profession_name_8ea2,
  _ovl02_purchase_item_name_9cd2,
  _ovl02_season_text_ids,
  _ovl02_selected_colony_offset,
  _ovl02_sprite_table_0260,
  _ovl02_str_0bba,
  _ovl02_str_0bc7,
  _ovl02_str_0bd5,
  _ovl02_str_0bdf,
  _ovl02_str_0be9,
  _ovl02_str_0bee,
  _ovl02_str_0bf6,
  _ovl02_str_0bf8,
  _ovl02_str_0c01,
  _ovl02_str_0c09,
  _ovl02_str_0c11,
  _ovl02_str_0c1a,
  _ovl02_str_0c20,
  _ovl02_str_0c29,
  _ovl02_str_0c31,
  _ovl02_str_0c3b,
  _ovl02_str_0c47,
  _ovl02_str_0c56,
  _ovl02_str_0c5f,
  _ovl02_str_0c68,
  _ovl02_str_0c74,
  _ovl02_str_0c7c,
  _ovl02_str_0cc0,
  _ovl02_str_0cc2,
  _ovl02_str_buyme0_0d29,
  _ovl02_str_buyme1_0d22,
  _ovl02_str_colonyunit_0ced,
  _ovl02_str_colonyunit_0d06,
  _ovl02_str_custom_0cb9,
  _ovl02_str_game_087c,
  _ovl02_str_howmuch1_0cc4,
  _ovl02_str_howmuch2_0ccd,
  _ovl02_str_howmuch3_0ce4,
  _ovl02_str_indianland_0c82,
  _ovl02_str_lobotomize_0cae,
  _ovl02_str_pipe_0ca3,
  _ovl02_str_plus_0ca8,
  _ovl02_str_renamecolony_0d30,
  _ovl02_str_separator_0d1d,
  _ovl02_str_shipoptions_0cf8,
  _ovl02_str_slash_0cac,
  _ovl02_str_unitoptions_0d11,
  _ovl02_table_0224,
  _ovl02_table_022a,
  _ovl02_table_0230,
  _ovl02_table_0236,
  _ovl02_table_023c,
  _ovl02_table_0242,
  _ovl02_table_0248,
  _ovl02_table_8d62,
  _ovl02_table_8dc8,
  _ovl02_table_8e32,
  _ovl02_table_8e5a,
  _ovl02_table_8ea6,
  _ovl02_table_8f82,
  _ovl02_table_8f87,
  _ovl02_table_8f88,
  _ovl02_terrain_owner_2f7b,
  _ovl02_tile_grid_8d9e,
  _ovl02_tile_grid_8df0,
  _ovl02_timer_8d5a,
  _ovl02_timer_8d5e,
  _ovl02_unit_order_314c,
  _ovl02_unit_owner_flags_3147,
  _ovl02_unit_tools_3159,
  _ovl02_unit_type_names,
  _ovl02_unit_type_text_ids,
  _ovl02_warehouse_type_names,
  _ovl02_word_033e,
  _ovl02_word_083a,
  _ovl02_word_083c,
  _ovl02_word_089e,
  _ovl02_word_08a0,
  _ovl02_word_2da8,
  _ovl02_word_2daa,
  _ovl02_word_2dac,
  _ovl02_word_2dae,
  _ovl02_word_2db4,
  _ovl02_word_2db6,
  _ovl02_word_2dd0,
  _ovl02_word_2de8,
  _ovl02_word_2df8,
  _ovl02_word_2e0a,
  _ovl02_word_2e10,
  _ovl02_word_2e12,
  _ovl02_word_2e2e,
  _ovl02_word_2e38,
  _ovl02_word_2e60,
  _ovl02_word_2eae,
  _ovl02_word_2eb0,
  _ovl02_word_2eb8,
  _ovl02_word_2f5e,
  _ovl02_word_839e,
  _ovl02_word_83a0,
  _ovl02_word_83a2,
  _ovl02_word_83a4,
  _ovl02_word_939a,
  _ovl02_word_93a0,
  _ovl02_word_93a2,
  _ovl02_word_93a4,
  _ovl02_word_93a6,
  _ovl02_word_93a8,
  _ovl02_word_93aa,
  _ovl02_word_93ae,
  _ovl02_word_97dc,
  _ovl02_word_97e0,
  _ovl02_wt_table_5236,
  _ovl03_endgame_active,
  _ovl03_independence_pending,
  _ovl05_bar_color_bg,
  _ovl05_cargo_name_ids,
  _ovl05_colony_bells_production,
  _ovl05_congress_nation,
  _ovl05_congress_skip_flag,
  _ovl05_continental_forces,
  _ovl05_currency_suffix,
  _ovl05_debug_reveal,
  _ovl05_difficulty_name_ids,
  _ovl05_exploits_section,
  _ovl05_font_89e_offset,
  _ovl05_font_89e_segment,
  _ovl05_game_flags_hi,
  _ovl05_game_flags_lo,
  _ovl05_game_section_name,
  _ovl05_hof_filename,
  _ovl05_hof_pct_prefix,
  _ovl05_hof_pct_suffix,
  _ovl05_hof_read_mode,
  _ovl05_hof_write_filename,
  _ovl05_hof_write_mode,
  _ovl05_indep_century,
  _ovl05_indep_year_mod100,
  _ovl05_independent_section,
  _ovl05_input_cancel_flag,
  _ovl05_labor_summary_ids,
  _ovl05_names_file,
  _ovl05_nation_colonist_count,
  _ovl05_nation_colors,
  _ovl05_nation_name_ids,
  _ovl05_nation_name_raw_8d42,
  _ovl05_nation_ship_capacity,
  _ovl05_rebel_pct_global,
  _ovl05_ref_forces,
  _ovl05_report_bg_prefix,
  _ovl05_score_prefix,
  _ovl05_score_section,
  _ovl05_scrollbar_flag_0070,
  _ovl05_season_name_ids,
  _ovl05_sprite_artillery,
  _ovl05_sprite_cont_army,
  _ovl05_sprite_cont_cavalry,
  _ovl05_sprite_man_o_war,
  _ovl05_sprite_ref_cavalry,
  _ovl05_sprite_ref_regular,
  _ovl05_sprite_table_offset,
  _ovl05_sprite_table_segment,
  _ovl05_str_alarm_label,
  _ovl05_str_avg_size_label,
  _ovl05_str_bonus_word,
  _ovl05_str_braves_label,
  _ovl05_str_cheat_no_score,
  _ovl05_str_citizens_label,
  _ovl05_str_close_button,
  _ovl05_str_colonies_label,
  _ovl05_str_colony_garrison_subtitle,
  _ovl05_str_colony_rebel_subtitle,
  _ovl05_str_colony_title,
  _ovl05_str_comma_of,
  _ovl05_str_congress_title,
  _ovl05_str_continental_title,
  _ovl05_str_currently_electing,
  _ovl05_str_early_indep_label,
  _ovl05_str_eliminated,
  _ovl05_str_fathers_score_label,
  _ovl05_str_fathers_title,
  _ovl05_str_foreign_title,
  _ovl05_str_hof_in_word,
  _ovl05_str_hof_president_word,
  _ovl05_str_hof_rating_word,
  _ovl05_str_hof_rebel_word,
  _ovl05_str_hof_score_word,
  _ovl05_str_hof_title,
  _ovl05_str_hof_viceroy_word,
  _ovl05_str_hof_year_word,
  _ovl05_str_independence_word,
  _ovl05_str_independent_prefix,
  _ovl05_str_indian_title,
  _ovl05_str_labor_subtitle,
  _ovl05_str_labor_title,
  _ovl05_str_liberty_bonus_label,
  _ovl05_str_merchant_label,
  _ovl05_str_military_label,
  _ovl05_str_mission_plural,
  _ovl05_str_mission_singular,
  _ovl05_str_naval_col_cargo,
  _ovl05_str_naval_col_dest,
  _ovl05_str_naval_col_location,
  _ovl05_str_naval_col_ship,
  _ovl05_str_naval_label,
  _ovl05_str_naval_title,
  _ovl05_str_newspaper,
  _ovl05_str_of_2de0,
  _ovl05_str_of_2dee,
  _ovl05_str_other_indep_label,
  _ovl05_str_population_label,
  _ovl05_str_printing_press,
  _ovl05_str_rebel_label,
  _ovl05_str_rebellion_header,
  _ovl05_str_ref_title,
  _ovl05_str_religious_title,
  _ovl05_str_score_title,
  _ovl05_str_sentiment_label,
  _ovl05_str_thousands_suffix,
  _ovl05_str_total_score_label,
  _ovl05_str_trade_col_buy,
  _ovl05_str_trade_col_gold,
  _ovl05_str_trade_col_sell,
  _ovl05_str_trade_col_tons,
  _ovl05_str_trade_prices_subtitle,
  _ovl05_str_trade_stock_subtitle,
  _ovl05_str_trade_title,
  _ovl05_str_tribe_defeated,
  _ovl05_str_villages_burned,
  _ovl05_string_table_2dba,
  _ovl05_text_color_highlight,
  _ovl05_text_color_normal,
  _ovl05_text_color_shadow,
  _ovl05_text_scratch,
  _ovl05_unit_goto_x_by_offset,
  _ovl05_unit_goto_y_by_offset,
  _ovl05_unit_order_by_offset,
  _ovl05_unit_owner_by_offset,
  _ovl05_unit_type_by_offset,
  _ovl05_unit_type_entry,
  _ovl05_unit_x_by_offset,
  _ovl05_unit_y_by_offset,
  _ovl05_village_owner_by_offset,
  _ovl05_woodpan2_name,
  _ovl05_woodpanl_name,
  _ovl05_zero_digit_str,
  _ovl10_bar_accent,
  _ovl10_bar_background,
  _ovl10_bar_normal,
  _ovl10_bar_pattern_color,
  _ovl10_bar_solid,
  _ovl10_char_class,
  _ovl10_group_highlight,
  _ovl10_group_highlight_pattern,
  _ovl10_item_accent,
  _ovl10_item_highlight,
  _ovl10_item_highlight_pattern,
  _ovl10_item_normal,
  _ovl10_item_solid,
  _ovl10_palette_resource_name,
  _ovl10_panel_background,
  _ovl10_panel_border,
  _ovl10_panel_pattern_color,
  _ovl10_screen_surface,
  _ovl11_indianburn_key,
  _ovl17_building_name_table,
  _ovl17_terrain_bonus_by_offset,
  _ovl17_tribe_name_table,
  _ovl17_unit_holds_by_offset,
  _ovl17_unit_name_table,
  _ovl17_unit_type_by_offset,
  _ovl23_game_year,
  _ovl24_line_buffer,
  _ovl24_record_extension,
  _ovl24_record_open_mode,
  _ovl24_token_buffer,
  _ovl28_chunk_size,
  _ovl28_codec_decode_a_fn,
  _ovl28_codec_decode_a_high,
  _ovl28_codec_decode_a_low,
  _ovl28_codec_decode_b_fn,
  _ovl28_codec_decode_b_high,
  _ovl28_codec_decode_b_low,
  _ovl28_codec_encode_a_fn,
  _ovl28_codec_encode_a_high,
  _ovl28_codec_encode_a_low,
  _ovl28_codec_encode_b_fn,
  _ovl28_codec_encode_b_high,
  _ovl28_codec_encode_b_low,
  _ovl28_codec_encode_direct_fn,
  _ovl28_codec_encode_direct_high,
  _ovl28_codec_encode_direct_low,
  _ovl28_codec_encode_memory_fn,
  _ovl28_codec_encode_memory_high,
  _ovl28_codec_encode_memory_low,
  _ovl28_codec_kind,
  _ovl28_codec_state,
  _ovl28_external_workspace,
  _ovl28_external_workspace_high,
  _ovl28_external_workspace_low,
  _ovl28_filename,
  _ovl28_header_signature,
  _ovl28_input_buffer,
  _ovl28_input_callback,
  _ovl28_input_callback_fn,
  _ovl28_input_callback_high,
  _ovl28_input_callback_low,
  _ovl28_input_handle,
  _ovl28_new_header_signature,
  _ovl28_open_count,
  _ovl28_output_buffer,
  _ovl28_output_callback,
  _ovl28_output_callback_fn,
  _ovl28_output_callback_high,
  _ovl28_output_callback_low,
  _ovl28_output_handle,
  _ovl28_read_count,
  _ovl28_read_count_high,
  _ovl28_read_count_low,
  _ovl28_read_remaining,
  _ovl28_read_remaining_high,
  _ovl28_read_remaining_low,
  _ovl28_workspace,
  _ovl28_workspace_high,
  _ovl28_workspace_low,
  _ovl28_workspace_name,
  _ovl28_workspace_release_callback,
  _ovl28_workspace_release_callback_high,
  _ovl28_workspace_release_callback_low,
  _ovl28_workspace_release_proc,
  _ovl28_write_remaining,
  _ovl28_write_remaining_high,
  _ovl28_write_remaining_low,
  _ovl28_written,
  _ovl28_written_high,
  _ovl28_written_low,
  _ovl29_additional_error_text,
  _ovl29_alloc_free_hi,
  _ovl29_alloc_free_lo,
  _ovl29_alloc_requested_hi,
  _ovl29_alloc_requested_lo,
  _ovl29_blank_report_line,
  _ovl29_blank_warning_line,
  _ovl29_bytes_were_free_suffix,
  _ovl29_bytes_when_only_infix,
  _ovl29_data_prefix,
  _ovl29_error_prefix,
  _ovl29_errors_db,
  _ovl29_has_alloc_failure,
  _ovl29_last_dos_error,
  _ovl29_line_delimiter,
  _ovl29_lookup_mode,
  _ovl29_min_report_severity,
  _ovl29_module_prefix,
  _ovl29_modules_db,
  _ovl29_recent_dos_error_prefix,
  _ovl29_recent_memory_check_prefix,
  _ovl29_report_mode,
  _ovl29_separator,
  _ovl29_stack_use_indicator_prefix,
  _ovl29_tried_to_allocate_prefix,
  _ovl29_warn_general,
  _ovl29_warn_special,
  _ovl30_cycle_filename,
  _ovl30_cycle_mode,
  _ovl30_cycle_table,
  _ovl30_cycle_table_header,
  _ovl30_debug_file,
  _ovl30_debug_section,
  _ovl30_debug_value_x,
  _ovl30_debug_value_y,
  _ovl30_debug_value_z,
  _ovl30_font_offset,
  _ovl30_font_segment,
  _ovl30_label_surface_descriptor,
  _ovl30_label_surface_words,
  _ovl30_loaded_segment,
  _ovl30_log_append_filename,
  _ovl30_log_append_mode,
  _ovl30_log_create_filename,
  _ovl30_log_create_mode,
  _ovl30_log_format,
  _ovl30_log_written,
  _ovl30_palette_mode,
  _ovl30_palette_update_active,
  _ovl30_tile_height,
  _ovl30_tile_shift,
  _ovl30_tile_width,
  _ovl30_use_fast_ports,
  _ovl30_use_literal_path,
  _ovl30_word_0184,
  _ovl30_word_0800,
  _ovl30_word_0802,
  _ovl30_word_0804,
  _ovl30_word_0806,
  _ovl30_word_832a,
  _ovl30_word_832c,
  _owner_format_bytes,
  _palette_mode,
  _palette_update_active,
  _panel_aux_mode,
  _panel_cargo_format,
  _panel_cargo_weights,
  _panel_colony_name_bytes,
  _panel_colony_special_format,
  _panel_current_native,
  _panel_cursor_mode,
  _panel_debug_flags,
  _panel_dim_color,
  _panel_footer_format,
  _panel_footer_y,
  _panel_fraction_suffix,
  _panel_gold_format,
  _panel_header_suffix,
  _panel_label_formats,
  _panel_location_format,
  _panel_nation_formats,
  _panel_nation_header_bytes,
  _panel_nation_location_formats,
  _panel_nation_treasury_hi_bytes,
  _panel_nation_treasury_lo_bytes,
  _panel_native_land_format,
  _panel_native_name_bytes,
  _panel_native_other_format,
  _panel_native_records,
  _panel_native_relation_format,
  _panel_order_formats,
  _panel_overflow_format,
  _panel_profession_formats,
  _panel_resource_formats,
  _panel_reveal_mode,
  _panel_rumor_format,
  _panel_season_formats,
  _panel_show_footer,
  _panel_show_native_stats,
  _panel_sprite_offset,
  _panel_sprite_segment,
  _panel_stock_format,
  _panel_strength_format,
  _panel_surface,
  _panel_tile_flag_a_format,
  _panel_tile_flag_b_format,
  _panel_tools_format,
  _panel_tribe_names,
  _panel_unclaimed_format,
  _panel_unit_cargo4_bytes,
  _panel_unit_cargo_cap_bytes,
  _panel_unit_display_name_bytes,
  _panel_unit_goto_x_bytes,
  _panel_unit_goto_y_bytes,
  _panel_unit_holds_bytes,
  _panel_unit_order_bytes,
  _panel_unit_owner_bytes,
  _panel_unit_profession_bytes,
  _panel_unit_selection_mode,
  _panel_unit_type_bytes,
  _panel_unknown_location_format,
  _panel_view_nation,
  _panel_village_kinds,
  _panel_village_mission_bytes,
  _panel_village_state_bytes,
  _panel_village_tribe_bytes,
  _pedia_article_font_offset,
  _pedia_article_font_segment,
  _pedia_back_buffer,
  _pedia_back_offset,
  _pedia_back_segment,
  _pedia_base_yield_label,
  _pedia_bonus_name_ids,
  _pedia_bonus_separator,
  _pedia_border_inner,
  _pedia_border_outer,
  _pedia_building_prefix,
  _pedia_building_records,
  _pedia_building_sprites_offset,
  _pedia_building_sprites_segment,
  _pedia_cargo_names,
  _pedia_cargo_prefix,
  _pedia_defense_label,
  _pedia_description_y,
  _pedia_draw_flags,
  _pedia_entry_count,
  _pedia_entry_kinds_address,
  _pedia_entry_kinds_offset,
  _pedia_entry_kinds_segment,
  _pedia_entry_subtypes_address,
  _pedia_entry_subtypes_offset,
  _pedia_entry_subtypes_segment,
  _pedia_exit_id,
  _pedia_expert_label,
  _pedia_extra_kind_label,
  _pedia_father_prefix,
  _pedia_father_records,
  _pedia_fg,
  _pedia_file_name,
  _pedia_first_column,
  _pedia_font_offset,
  _pedia_font_segment,
  _pedia_icons_offset,
  _pedia_icons_segment,
  _pedia_land_yield_label,
  _pedia_loaded_text,
  _pedia_misc_count,
  _pedia_misc_name_ids,
  _pedia_misc_names,
  _pedia_misc_prefix,
  _pedia_mouse_active,
  _pedia_mouse_clicked,
  _pedia_mouse_x,
  _pedia_mouse_y,
  _pedia_movement_label,
  _pedia_next_page_id,
  _pedia_prerequisite_label,
  _pedia_preview_context,
  _pedia_profession_prefix,
  _pedia_profession_records,
  _pedia_screen,
  _pedia_screen_offset,
  _pedia_screen_segment,
  _pedia_sea_yield_label,
  _pedia_section_name,
  _pedia_selected_fg,
  _pedia_selection_bg,
  _pedia_special_bonus_name,
  _pedia_string_ids_address,
  _pedia_string_ids_offset,
  _pedia_string_ids_segment,
  _pedia_terrain_bonus_index,
  _pedia_terrain_move,
  _pedia_terrain_pattern,
  _pedia_terrain_prefix,
  _pedia_terrain_records,
  _pedia_terrain_separator,
  _pedia_terrain_sprites_offset,
  _pedia_terrain_sprites_segment,
  _pedia_terrain_yields,
  _pedia_text_font_offset,
  _pedia_text_font_segment,
  _pedia_tile_graphics_offset,
  _pedia_tile_graphics_segment,
  _pedia_title_id,
  _pedia_topic_name,
  _pedia_unit_cargo_cap,
  _pedia_unit_count,
  _pedia_unit_flags,
  _pedia_unit_orders,
  _pedia_unit_prefix,
  _pedia_unit_stat2_label,
  _pedia_unit_stat3_label,
  _pedia_unit_stat4_label,
  _pedia_unit_stat5_label,
  _pedia_unit_stats_heading,
  _pedia_unit_status_detail,
  _pedia_unit_status_label,
  _pedia_unit_type_records,
  _pedia_unit_types,
  _pedia_unit_variants,
  _pedia_unknown_cargo_label,
  _pedia_wood_panel_name,
  _pedia_yield_detail_label,
  _pedia_yield_suffix_label,
  _pickmusic_key,
  _planning_best_cargo,
  _planning_best_cargo_score,
  _planning_bonus_accumulator,
  _planning_food_baseline,
  _player_array,
  _player_is_ai_by_offset,
  _player_start_word_at_offset,
  _player_status_table,
  _player_status_table2,
  _pop_score_table,
  _preserve_allocation_name,
  _preserved_rectangle,
  _preserved_rectangle_address_high,
  _preserved_rectangle_address_low,
  _preserved_rectangle_record,
  _prev_mouse_x,
  _prev_mouse_y,
  _prod_delta_table,
  _production_cache_scratch_a,
  _production_cache_scratch_b,
  _production_query_colonist_slot,
  _profession_cargo_map,
  _profession_field_04_at_offset,
  _profession_field_06_at_offset,
  _profession_name_a_at_offset,
  _profession_name_b_at_offset,
  _profession_names_by_offset,
  _raw_byte_0383,
  _raw_byte_0584,
  _raw_timer_tick_hi,
  _raw_timer_tick_lo,
  _rebel_percent_global,
  _rebel_sentiment_decade,
  _rebel_sentiment_pct_word,
  _rebel_unrest_label,
  _render_busy,
  _render_suppressed,
  _render_units,
  _report_data_0000,
  _report_population_count_format,
  _report_sprite_x,
  _report_sprite_y,
  _report_surface_offset,
  _report_surface_segment,
  _resource_allocation_prefix,
  _resource_arena_base,
  _resource_arena_base_low,
  _resource_arena_cursor,
  _resource_arena_cursor_high,
  _resource_arena_cursor_low,
  _resource_arena_load_count,
  _resource_arena_offer,
  _resource_arena_offer_high,
  _resource_arena_offer_low,
  _resource_arena_offer_size,
  _resource_arena_offer_size_high,
  _resource_arena_offer_size_low,
  _resource_arena_remaining,
  _resource_arena_remaining_high,
  _resource_arena_remaining_low,
  _resource_blob_extension,
  _resource_blob_mode,
  _resource_building_address,
  _resource_building_address_low,
  _resource_building_name,
  _resource_context_code,
  _resource_default_extension,
  _resource_icons_address,
  _resource_icons_address_low,
  _resource_icons_name,
  _resource_load_status,
  _resource_palette_destination,
  _resource_palette_extension,
  _resource_palette_mode,
  _resource_phys0_address,
  _resource_phys0_address_low,
  _resource_phys0_default,
  _resource_phys0_default_high,
  _resource_phys0_default_low,
  _resource_phys0_name,
  _resource_read_mode,
  _resource_requested_bytes,
  _resource_requested_bytes_high,
  _resource_requested_bytes_low,
  _resource_seed,
  _resource_table_extension,
  _resource_table_mode,
  _resource_weights,
  _resource_work_tally,
  _retain_preserved_rectangle,
  _reveal_all,
  _route_resource_names,
  _royal_background_surface,
  _royal_font_key,
  _royal_force_counts,
  _rule_link_category_at_offset,
  _rule_link_extra_at_offset,
  _rule_link_flags_at_offset,
  _rule_link_kind_at_offset,
  _rule_link_successor_at_offset,
  _save_block_0336,
  _save_block_5ad6,
  _save_block_8cfc,
  _save_block_9180,
  _save_block_9184,
  _save_block_918c,
  _save_block_91cc,
  _save_block_924c,
  _save_block_9408,
  _save_block_940c,
  _save_block_9410,
  _save_block_9414,
  _save_block_9418,
  _save_block_941c,
  _save_block_9424,
  _save_block_9428,
  _save_block_942c,
  _save_block_944e,
  _save_block_947e,
  _save_block_948e,
  _save_block_94a6,
  _save_block_94e6,
  _save_block_9526,
  _save_block_9572,
  _save_block_95b2,
  _save_block_95f2,
  _save_block_9622,
  _save_block_962a,
  _save_error_key,
  _save_format_selector,
  _save_format_version,
  _save_good_key,
  _save_inspect_mode,
  _save_map_dimensions,
  _save_mem_key,
  _save_memory_key,
  _save_player_control_at_offset,
  _save_read_mode,
  _save_slot_occupied,
  _save_summary_format_id,
  _save_write_mode,
  _saved_conventional_low_water,
  _saved_extended_low_water,
  _saved_video_mode,
  _scaled_cursor_x,
  _scaled_cursor_y,
  _score_difficulty_byte,
  _scored_unit_count,
  _screen_height,
  _screen_width,
  _scroll_x,
  _scroll_y,
  _season_format_bytes,
  _seg000_anim_save_surface,
  _seg000_animation_render_scale,
  _seg000_back_buffer_offset,
  _seg000_back_buffer_segment,
  _seg000_back_surface,
  _seg000_colonies,
  _seg000_cursor_grid_offset_x,
  _seg000_cursor_grid_offset_y,
  _seg000_default_font_resource,
  _seg000_default_text_background,
  _seg000_default_text_foreground,
  _seg000_dialog_append_suffix,
  _seg000_dialog_font_offset,
  _seg000_dialog_font_segment,
  _seg000_dialog_input_flag,
  _seg000_dialog_text_buffer,
  _seg000_dispatch_suffix_50,
  _seg000_dispatch_suffix_52,
  _seg000_dispatch_suffix_55,
  _seg000_dispatch_suffix_58,
  _seg000_dispatch_suffix_5c,
  _seg000_dispatch_suffix_5e,
  _seg000_dispatch_suffix_60,
  _seg000_dispatch_suffix_62,
  _seg000_dispatch_suffix_64,
  _seg000_dispatch_suffix_66,
  _seg000_dispatch_suffix_68,
  _seg000_dispatch_suffix_6a,
  _seg000_display_list_counts,
  _seg000_display_list_entries,
  _seg000_display_list_secondary,
  _seg000_event_flag_bytes,
  _seg000_font_secondary_resource,
  _seg000_font_table,
  _seg000_format_render_text_suffix,
  _seg000_game_options_high,
  _seg000_game_options_low,
  _seg000_intro_caption_buffer,
  _seg000_intro_dialog_prefix,
  _seg000_intro_difficulty_resources,
  _seg000_intro_display_enabled,
  _seg000_intro_display_restore,
  _seg000_intro_done,
  _seg000_intro_filename_prefix,
  _seg000_intro_last_tick_high,
  _seg000_intro_last_tick_low,
  _seg000_intro_nation_resources,
  _seg000_intro_record_name,
  _seg000_intro_slide_count,
  _seg000_intro_style_flags,
  _seg000_intro_surface,
  _seg000_intro_text_filename,
  _seg000_intro_text_x,
  _seg000_intro_text_y,
  _seg000_intro_zero_digit,
  _seg000_midi_enabled,
  _seg000_mouse_present_display,
  _seg000_music_phase_seed,
  _seg000_music_requested_track,
  _seg000_music_saved_era,
  _seg000_music_tempo_seed,
  _seg000_nation_colors,
  _seg000_normal_font_offset,
  _seg000_normal_font_segment,
  _seg000_scrollbar_list_count,
  _seg000_scrollbar_number_indicators,
  _seg000_sprite_table_offset,
  _seg000_sprite_table_segment,
  _seg000_text_buffer_descriptor,
  _seg000_text_buffer_entry_count,
  _seg000_tile_height,
  _seg000_tile_width,
  _seg000_timed_input_deadline_high,
  _seg000_timed_input_deadline_low,
  _seg000_timer_animation_enabled,
  _seg000_timer_previous_buttons_low,
  _seg000_tribe_colors,
  _seg000_tribe_nations,
  _seg000_tribes,
  _seg000_turn_attack_pending,
  _seg000_turn_exit_flag,
  _seg000_unit_order_badge_chars,
  _seg000_unit_render_display_flags,
  _seg000_unit_render_show_all,
  _seg000_unit_type_info,
  _seg000_view_nation_word,
  _seg000_wrapped_text_prompt,
  _seg000_zero_pad_char,
  _seg000_zoom_shift,
  _seg003_active_timer_offset,
  _seg003_active_timer_segment,
  _seg003_animation_tile_height,
  _seg003_animation_tile_width,
  _seg003_back_buffer_offset,
  _seg003_back_buffer_segment,
  _seg003_back_surface,
  _seg003_crt_transfer_mode_word,
  _seg003_cursor_buffer_start,
  _seg003_cursor_cached_x,
  _seg003_cursor_cached_y,
  _seg003_cursor_custom_disabled,
  _seg003_cursor_grid_offset_x,
  _seg003_cursor_grid_offset_y,
  _seg003_cursor_save_buffer_offset,
  _seg003_cursor_save_buffer_segment,
  _seg003_cursor_saved_dimensions,
  _seg003_cursor_saved_offset,
  _seg003_cursor_saved_screen_offset,
  _seg003_cursor_saved_segment,
  _seg003_cursor_saved_sprite_offset,
  _seg003_cursor_saved_x,
  _seg003_cursor_scanline_stride,
  _seg003_cursor_shape_mask,
  _seg003_cursor_skip_x,
  _seg003_cursor_skip_y,
  _seg003_cursor_sprite_offset,
  _seg003_cursor_surface,
  _seg003_cursor_visible_height,
  _seg003_cursor_visible_width,
  _seg003_cursor_visible_x,
  _seg003_cursor_visible_y,
  _seg003_custom_cursor_mode,
  _seg003_dispatch_table_words,
  _seg003_display_screen_arg0,
  _seg003_display_screen_arg1,
  _seg003_draw_origin_linear_offset,
  _seg003_draw_rect_video_column,
  _seg003_draw_rect_video_offset,
  _seg003_file_extension_separator,
  _seg003_font_palette,
  _seg003_format_directory,
  _seg003_format_locale_mode,
  _seg003_front_surface,
  _seg003_mouse_coord_x_shift,
  _seg003_mouse_coord_y_shift,
  _seg003_mouse_deferred_raw_x,
  _seg003_mouse_deferred_raw_y,
  _seg003_mouse_event_lock,
  _seg003_mouse_init_byte_05ab,
  _seg003_mouse_present_word,
  _seg003_mouse_video_mode_word,
  _seg003_num_active_timer_slots,
  _seg003_numeric_prefix_char_class,
  _seg003_palette_anim_offset,
  _seg003_palette_anim_segment,
  _seg003_palette_rotate_scratch,
  _seg003_path_backslash_a,
  _seg003_path_backslash_b,
  _seg003_primary_clip_height,
  _seg003_primary_clip_offset,
  _seg003_primary_clip_segment,
  _seg003_primary_clip_stride,
  _seg003_save_filename_template,
  _seg003_save_read_mode,
  _seg003_save_slot_cursor,
  _seg003_save_slot_in_use,
  _seg003_save_write_mode,
  _seg003_sprite_table_offset,
  _seg003_sprite_table_segment,
  _seg003_timer_animation_enabled,
  _seg003_timer_animation_mode,
  _seg003_timer_byte_0378,
  _seg003_timer_callback_enabled,
  _seg003_timer_callback_offset,
  _seg003_timer_callback_segment,
  _seg003_timer_divider_0376,
  _seg003_timer_divider_0377,
  _seg003_timer_frame_skip_counter,
  _seg003_timer_install_flag,
  _seg003_timer_palette_entry_count,
  _seg003_timer_saved_callback_sp,
  _seg003_timer_saved_callback_ss,
  _seg003_timer_saved_interrupt_sp,
  _seg003_timer_saved_interrupt_ss,
  _seg003_timer_slot_timestamps,
  _seg003_timer_slots,
  _seg003_turn_display_word,
  _seg003_turn_viewport_cache_x,
  _seg003_turn_viewport_cache_y,
  _seg003_unit_info_nation_index_word,
  _seg003_unit_info_nation_text_ids,
  _seg003_unit_render_show_all,
  _seg003_unit_render_view_nation,
  _seg003_unit_type_name_table,
  _seg003_vga_palette_burst_limit,
  _seg003_viewport_cursor_game_mode,
  _seg003_viewport_cursor_visibility,
  _seg003_viewport_cursor_zoom,
  _seg004_c_file_info_prefix,
  _seg004_ctrl_break_irq,
  _seg004_ctrl_break_saved,
  _seg004_device_name_table,
  _seg004_dos_errno_map,
  _seg004_ds_memory,
  _seg004_near_heap,
  _seg004_null_string,
  _seg004_null_string_len,
  _seg004_printf_state_table,
  _seg004_tmp_dir_prefix,
  _seg004_tmp_separator,
  _seg005_atexit_table,
  _seg005_audio_device_table,
  _seg005_audio_read_remaining,
  _seg005_audio_read_total,
  _seg005_audio_write_remaining,
  _seg005_audio_written,
  _seg005_cmd_switch_prefix,
  _seg005_comspec_env_name,
  _seg005_crt_dos_errno,
  _seg005_crt_dos_handle_limit,
  _seg005_crt_env_file_info_prefix,
  _seg005_crt_errno,
  _seg005_crt_fmode_flags,
  _seg005_crt_handle_flags,
  _seg005_crt_inherit_handles,
  _seg005_crt_psp_segment,
  _seg005_crt_stack_limit,
  _seg005_crt_umask,
  _seg005_ctrlc_vector_off,
  _seg005_ctrlc_vector_seg,
  _seg005_dos_version_major,
  _seg005_dos_version_minor,
  _seg005_driver_vector_table,
  _seg005_exec_child_segment,
  _seg005_exec_env_size,
  _seg005_exec_saved_mcb,
  _seg005_file_extensions,
  _seg005_heap_min_block_size,
  _seg005_overlay_exec_load_seg,
  _seg005_overlay_exec_reloc_seg,
  _seg005_overlay_mcb_owner,
  _seg005_path_env_name,
  _seg005_path_separator,
  _seg005_sound_music_entry_seg,
  _seg005_sound_sfx_entry_seg,
  _seg005_sound_status_entry_seg,
  _seg005_xms_available,
  _seg005_xms_entry_offset,
  _seg005_xms_entry_segment,
  _seg005_xms_handle_count,
  _seg005_xms_handle_table,
  _seg005_xms_init_done,
  _seg005_xms_slot_a,
  _seg005_xms_slot_b,
  _seg005_xms_slot_mode,
  _seg005_xms_umb_base,
  _seg005_xms_version,
  _selected_colony_offset,
  _session_active,
  _session_flags,
  _signed_lookup_02ca,
  _skip_intro_video,
  _sound_channel_mask,
  _sound_driver_active,
  _sound_effect_id,
  _sound_effect_timer,
  _sound_mode,
  _sound_music_entry_offset,
  _sound_playing,
  _sound_sfx_entry_offset,
  _sound_status_entry_offset,
  _sound_tick_flag,
  _spain_bonus_label,
  _sprite_data_offset,
  _sprite_data_segment,
  _sprite_offset_x,
  _sprite_offset_y,
  _sprite_sheet_offset,
  _sprite_sheet_segment,
  _sprite_x_low_byte,
  _startup_america_234f,
  _startup_artillery_count_total_word,
  _startup_autoplay_flag_byte,
  _startup_backbuffer_offset_word,
  _startup_backbuffer_segment_word,
  _startup_beginmenu_2345,
  _startup_colony_flag_state_word,
  _startup_colony_prefix,
  _startup_country_names_table,
  _startup_cursor_key,
  _startup_cursor_segment,
  _startup_dialog_default_accent_byte,
  _startup_dialog_default_background_byte,
  _startup_dialog_default_border_byte,
  _startup_dialog_default_bottom_byte,
  _startup_dialog_default_left_byte,
  _startup_dialog_default_primary_byte,
  _startup_dialog_default_right_byte,
  _startup_dialog_default_width_byte,
  _startup_display_ptr_hi_word,
  _startup_display_ptr_lo_word,
  _startup_ds_0104_word,
  _startup_ds_018c_word,
  _startup_ds_082e_word,
  _startup_ds_083a_word,
  _startup_ds_14a4_word,
  _startup_ds_14a8_word,
  _startup_ds_14ae_word,
  _startup_ds_14b0_word,
  _startup_ds_14b2_word,
  _startup_ds_14b4_word,
  _startup_ds_14b6_word,
  _startup_ds_14b8_word,
  _startup_ds_14ba_word,
  _startup_ds_1f56_byte,
  _startup_ds_1f9e_word,
  _startup_ds_1fa0_word,
  _startup_ds_260a_word,
  _startup_ds_53de_word,
  _startup_ds_8334_word,
  _startup_ds_8336_word,
  _startup_ds_83a8_word,
  _startup_ds_8d80_word,
  _startup_ds_917a_word,
  _startup_ds_9400_word,
  _startup_ds_9402_word,
  _startup_ds_9404_word,
  _startup_ds_9406_word,
  _startup_empty_slot_label,
  _startup_end_turn_flag_byte,
  _startup_error_code,
  _startup_european_power_count_byte,
  _startup_expedition_man_o_war_word,
  _startup_expeditionary_force_2_table,
  _startup_expeditionary_force_table,
  _startup_font_intro,
  _startup_font_tiny,
  _startup_forced_view_nation_word,
  _startup_forested_21bf,
  _startup_game_section,
  _startup_gfx_rect_a,
  _startup_gfx_rect_a_flags_word,
  _startup_gfx_rect_a_ptr_word,
  _startup_gfx_rect_b,
  _startup_gfx_state_ptrs_word,
  _startup_head_flags_hi_byte,
  _startup_head_flags_lo_word,
  _startup_head_save_slot_word,
  _startup_indian_nation_count_byte,
  _startup_key_actions,
  _startup_key_amer2_mp,
  _startup_key_attitude,
  _startup_key_attitudinal,
  _startup_key_building,
  _startup_key_cargo,
  _startup_key_cheat,
  _startup_key_class,
  _startup_key_cmessage,
  _startup_key_cmisc,
  _startup_key_colonyname,
  _startup_key_colors,
  _startup_key_country,
  _startup_key_ctitle,
  _startup_key_difficulty,
  _startup_key_eurolabel,
  _startup_key_fathers,
  _startup_key_founding,
  _startup_key_game,
  _startup_key_homeport,
  _startup_key_info,
  _startup_key_kinglss,
  _startup_key_labels,
  _startup_key_leadername_2218,
  _startup_key_levels,
  _startup_key_menu,
  _startup_key_misc,
  _startup_key_miscellaneous,
  _startup_key_mission,
  _startup_key_names,
  _startup_key_nationabbrev,
  _startup_key_nationality,
  _startup_key_orders_20af,
  _startup_key_orders_225d,
  _startup_key_other_names,
  _startup_key_pedia_20d3,
  _startup_key_pedia_22ec,
  _startup_key_professions,
  _startup_key_reports,
  _startup_key_resource,
  _startup_key_route,
  _startup_key_scenario,
  _startup_key_seasons,
  _startup_key_trade,
  _startup_key_tribes,
  _startup_key_unforested,
  _startup_key_unit,
  _startup_key_values,
  _startup_key_viceroy,
  _startup_key_view,
  _startup_last_colony_viewed_word,
  _startup_last_tribe_viewed_word,
  _startup_last_unit_viewed_word,
  _startup_loadgame_key,
  _startup_map_cursor_layer_word,
  _startup_map_cursor_offset_word,
  _startup_map_filename_8554,
  _startup_map_fourth_layer_offset,
  _startup_map_fourth_layer_segment,
  _startup_map_overlay_count_buffer,
  _startup_map_scroll_cols_word,
  _startup_map_scroll_rows_word,
  _startup_map_surface_offset,
  _startup_map_surface_rows,
  _startup_map_surface_segment,
  _startup_map_surface_stride,
  _startup_nation_relations_table,
  _startup_opentile_key,
  _startup_other_21c8,
  _startup_other_terrain_names_table,
  _startup_palette_key,
  _startup_parch_key,
  _startup_price_accumulators_table,
  _startup_resource_counter_c_word,
  _startup_resource_names_table,
  _startup_save_extension,
  _startup_save_signature_text,
  _startup_savegame_key,
  _startup_season_names_table,
  _startup_show_all_nations_word,
  _startup_sound_key,
  _startup_sound_mode,
  _startup_sound_options_byte,
  _startup_sound_options_word,
  _startup_sound_word_260c,
  _startup_sound_word_260e,
  _startup_sound_word_2610,
  _startup_sound_word_2612,
  _startup_sound_word_2614,
  _startup_sound_word_2616,
  _startup_surface_8330,
  _startup_table_2f7a_byte,
  _startup_table_5232_byte,
  _startup_table_5238_byte,
  _startup_table_523b_byte,
  _startup_table_523c_byte,
  _startup_table_523d_byte,
  _startup_table_883a_byte,
  _startup_table_883b_byte,
  _startup_table_883c_byte,
  _startup_table_8f87_byte,
  _startup_table_8f8b_byte,
  _startup_table_9654_byte,
  _startup_table_9655_byte,
  _startup_table_9656_byte,
  _startup_table_9657_byte,
  _startup_table_96fc_byte,
  _startup_table_96fd_byte,
  _startup_table_96fe_byte,
  _startup_table_96ff_byte,
  _startup_table_9700_byte,
  _startup_table_9701_byte,
  _startup_table_9702_byte,
  _startup_table_9703_byte,
  _startup_table_9704_byte,
  _startup_terrain_key,
  _startup_timer_high,
  _startup_visible_cols_buffer,
  _startup_visible_rows_buffer,
  _startup_woodtile_key,
  _startup_word_table_1e7e,
  _status_message_index,
  _system_allocation_name,
  _terrain_cost_by_offset,
  _terrain_cursor_offset,
  _terrain_cursor_segment,
  _terrain_defense_at_offset,
  _terrain_display_mode,
  _terrain_has_yield_by_offset,
  _terrain_label,
  _terrain_layer_offset,
  _terrain_layer_segment,
  _terrain_movement_at_offset,
  _terrain_name_at_offset,
  _terrain_resource_table,
  _terrain_rule_04_at_offset,
  _terrain_rule_05_at_offset,
  _terrain_source_height,
  _terrain_source_offset,
  _terrain_source_segment,
  _terrain_source_stride,
  _terrain_sprite_sheet_offset,
  _terrain_sprite_sheet_segment,
  _tile_bonus_cache,
  _tile_bonus_cache_valid,
  _tile_checker_phase,
  _tile_checker_phase_byte,
  _tile_owner_grid_a,
  _tile_owner_grid_b,
  _tile_pixel_height,
  _tile_pixel_width,
  _tile_pixel_x,
  _tile_pixel_y,
  _tile_sheet_offset,
  _tile_sheet_segment,
  _timer_callback_pending,
  _timer_callback_reentrant_count,
  _timer_callback_running,
  _timer_tick_hi,
  _timer_tick_lo,
  _tory_unrest_label,
  _trade_gold_by_nation,
  _trade_route_count,
  _trade_tons_by_nation,
  _tribe_colors,
  _tribe_count,
  _tribe_flags_by_offset,
  _tribe_name_a_at_offset,
  _tribe_name_b_at_offset,
  _tribe_name_c_at_offset,
  _tribe_plural_ids,
  _tribe_policy_bytes,
  _tribe_singular_ids,
  _tribe_title_ids,
  _turn,
  _turn_processing,
  _unit_artwork_bytes,
  _unit_attack_base_by_offset,
  _unit_cargo_at_offset,
  _unit_colony_by_offset,
  _unit_count,
  _unit_cycle_by_offset,
  _unit_goto_x_at_offset,
  _unit_goto_y_at_offset,
  _unit_order_at_offset,
  _unit_order_by_offset,
  _unit_prod_table,
  _unit_profession_by_offset,
  _unit_selection_mode,
  _unit_target_x_by_offset,
  _unit_target_y_by_offset,
  _unit_tile_x_bytes,
  _unit_tile_y_bytes,
  _unit_type_at_offset,
  _unit_type_by_offset,
  _unit_type_bytes,
  _unit_type_name_id_at_offset,
  _unit_x_by_offset,
  _unit_y_by_offset,
  _unittypeprops_combat_attack_base_at_offset,
  _unittypeprops_combat_defense_base_at_offset,
  _unittypeprops_construction_hammer_base_at_offset,
  _unittypeprops_construction_tool_base_at_offset,
  _unittypeprops_move_budget_at_offset,
  _unknown_profession_format,
  _value_names,
  _veteran_label,
  _view_mask,
  _view_nation_word,
  _viewport_bottom,
  _viewport_left,
  _viewport_right,
  _viewport_target_x,
  _viewport_target_y,
  _viewport_tile_x_adjust,
  _viewport_tile_y_adjust,
  _viewport_top,
  _viewport_x,
  _viewport_y,
  _visibility_cursor_offset,
  _visibility_cursor_segment,
  _visibility_layer_offset,
  _visibility_layer_segment,
  _visit_unit_type_attack_by_offset,
  _visit_unit_type_by_offset,
  _wagon_train_limit_by_nation,
  _wood_panel_resource,
  _woodcut_display_flag,
  _woodcut_extension,
  _woodcut_file_prefix,
  _woodcut_font_name,
  _woodcut_frame_name,
  _woodcut_nameplate_name,
  _woodcut_option_byte,
  _woodcut_palette_offset,
  _woodcut_palette_segment,
  _woodcut_text_file,
  _woodcut_text_section,
  _woodcut_title_separator,
  _woodcut_year,
  _worker_assignment_best_score,
  _worker_assignment_best_yield,
  _x_offsets,
  _y_offsets,
  _year,
  _sprite_resource,
  _seg005_heap_limit,
  _crt_environment_vector,
  _seg003_stack_bottom_ptr,
  _seg005_exec_env_copy,
  _seg005_crt_environ,
  _current_nation,
  _ovl05_nation_stats,
  _current_colony,
  _current_tribe,
  _ovl05_village_row_ptr,
  _current_native_nation,
  _dialog_key_override_value,
  _ovl24_text_cursor,
  _seg005_audio_write_ptr,
  _seg005_audio_read_ptr,
  wasmMemory;


function assignWasmExports(wasmExports) {
  _free = wasmExports['free'];
  _native39_set_broadcast = Module['_native39_set_broadcast'] = wasmExports['native39_set_broadcast'];
  _native39_set_spectator = Module['_native39_set_spectator'] = wasmExports['native39_set_spectator'];
  _native39_set_key_delay = Module['_native39_set_key_delay'] = wasmExports['native39_set_key_delay'];
  _native39_set_sim_speed = Module['_native39_set_sim_speed'] = wasmExports['native39_set_sim_speed'];
  _native39_set_instant_load_slot = Module['_native39_set_instant_load_slot'] = wasmExports['native39_set_instant_load_slot'];
  _native39_inject_token = Module['_native39_inject_token'] = wasmExports['native39_inject_token'];
  _main = Module['_main'] = wasmExports['__main_argc_argv'];
  _malloc = wasmExports['malloc'];
  _native39_set_muted = Module['_native39_set_muted'] = wasmExports['native39_set_muted'];
  _native39_reset_music = Module['_native39_reset_music'] = wasmExports['native39_reset_music'];
  __emscripten_timeout = wasmExports['_emscripten_timeout'];
  __emscripten_stack_restore = wasmExports['_emscripten_stack_restore'];
  __emscripten_stack_alloc = wasmExports['_emscripten_stack_alloc'];
  _emscripten_stack_get_current = wasmExports['emscripten_stack_get_current'];
  dynCall_v = dynCalls['v'] = wasmExports['dynCall_v'];
  dynCall_iii = dynCalls['iii'] = wasmExports['dynCall_iii'];
  dynCall_vi = dynCalls['vi'] = wasmExports['dynCall_vi'];
  dynCall_viii = dynCalls['viii'] = wasmExports['dynCall_viii'];
  dynCall_ii = dynCalls['ii'] = wasmExports['dynCall_ii'];
  dynCall_iiii = dynCalls['iiii'] = wasmExports['dynCall_iiii'];
  dynCall_vii = dynCalls['vii'] = wasmExports['dynCall_vii'];
  dynCall_iiiiii = dynCalls['iiiiii'] = wasmExports['dynCall_iiiiii'];
  dynCall_viiii = dynCalls['viiii'] = wasmExports['dynCall_viiii'];
  dynCall_viiiii = dynCalls['viiiii'] = wasmExports['dynCall_viiiii'];
  dynCall_iiiii = dynCalls['iiiii'] = wasmExports['dynCall_iiiii'];
  dynCall_iiiiiiii = dynCalls['iiiiiiii'] = wasmExports['dynCall_iiiiiiii'];
  dynCall_iiiiiiiiii = dynCalls['iiiiiiiiii'] = wasmExports['dynCall_iiiiiiiiii'];
  dynCall_iiiiiiiiiiiiiiff = dynCalls['iiiiiiiiiiiiiiff'] = wasmExports['dynCall_iiiiiiiiiiiiiiff'];
  dynCall_iiiiiiiii = dynCalls['iiiiiiiii'] = wasmExports['dynCall_iiiiiiiii'];
  dynCall_viiiiiii = dynCalls['viiiiiii'] = wasmExports['dynCall_viiiiiii'];
  dynCall_viiiiiiiiiii = dynCalls['viiiiiiiiiii'] = wasmExports['dynCall_viiiiiiiiiii'];
  dynCall_iiiiiidiiff = dynCalls['iiiiiidiiff'] = wasmExports['dynCall_iiiiiidiiff'];
  dynCall_ji = dynCalls['ji'] = wasmExports['dynCall_ji'];
  dynCall_jiji = dynCalls['jiji'] = wasmExports['dynCall_jiji'];
  dynCall_i = dynCalls['i'] = wasmExports['dynCall_i'];
  dynCall_vffff = dynCalls['vffff'] = wasmExports['dynCall_vffff'];
  dynCall_vf = dynCalls['vf'] = wasmExports['dynCall_vf'];
  dynCall_viiiiiiii = dynCalls['viiiiiiii'] = wasmExports['dynCall_viiiiiiii'];
  dynCall_viiiiiiiii = dynCalls['viiiiiiiii'] = wasmExports['dynCall_viiiiiiiii'];
  dynCall_vff = dynCalls['vff'] = wasmExports['dynCall_vff'];
  dynCall_vfi = dynCalls['vfi'] = wasmExports['dynCall_vfi'];
  dynCall_viif = dynCalls['viif'] = wasmExports['dynCall_viif'];
  dynCall_vif = dynCalls['vif'] = wasmExports['dynCall_vif'];
  dynCall_viff = dynCalls['viff'] = wasmExports['dynCall_viff'];
  dynCall_vifff = dynCalls['vifff'] = wasmExports['dynCall_vifff'];
  dynCall_viffff = dynCalls['viffff'] = wasmExports['dynCall_viffff'];
  dynCall_viiiiii = dynCalls['viiiiii'] = wasmExports['dynCall_viiiiii'];
  dynCall_vfff = dynCalls['vfff'] = wasmExports['dynCall_vfff'];
  dynCall_iidiiiii = dynCalls['iidiiiii'] = wasmExports['dynCall_iidiiiii'];
  _asyncify_start_unwind = wasmExports['asyncify_start_unwind'];
  _asyncify_stop_unwind = wasmExports['asyncify_stop_unwind'];
  _asyncify_start_rewind = wasmExports['asyncify_start_rewind'];
  _asyncify_stop_rewind = wasmExports['asyncify_stop_rewind'];
  memory = wasmMemory = wasmExports['memory'];
  _g_dos_ds = Module['_g_dos_ds'] = wasmExports['g_dos_ds'].value;
  __indirect_function_table = wasmExports['__indirect_function_table'];
  _crt_streams = Module['_crt_streams'] = wasmExports['crt_streams'].value;
  _crt_buffer_info = Module['_crt_buffer_info'] = wasmExports['crt_buffer_info'].value;
  _crt_dos_handle_limit = Module['_crt_dos_handle_limit'] = wasmExports['crt_dos_handle_limit'].value;
  _crt_handle_flags = Module['_crt_handle_flags'] = wasmExports['crt_handle_flags'].value;
  _view_nation = Module['_view_nation'] = wasmExports['view_nation'].value;
  _seg004_vga_framebuffer = Module['_seg004_vga_framebuffer'] = wasmExports['seg004_vga_framebuffer'].value;
  _Colony = Module['_Colony'] = wasmExports['Colony'].value;
  _Nation = Module['_Nation'] = wasmExports['Nation'].value;
  _NativeNation = Module['_NativeNation'] = wasmExports['NativeNation'].value;
  _Ovl01ProfessionName = Module['_Ovl01ProfessionName'] = wasmExports['Ovl01ProfessionName'].value;
  _Ovl01UnitRow = Module['_Ovl01UnitRow'] = wasmExports['Ovl01UnitRow'].value;
  _Ovl01UnitTypeDesc = Module['_Ovl01UnitTypeDesc'] = wasmExports['Ovl01UnitTypeDesc'].value;
  _Player = Module['_Player'] = wasmExports['Player'].value;
  _Tribe = Module['_Tribe'] = wasmExports['Tribe'].value;
  _Unit = Module['_Unit'] = wasmExports['Unit'].value;
  _UnitTypeProps = Module['_UnitTypeProps'] = wasmExports['UnitTypeProps'].value;
  _action_names = Module['_action_names'] = wasmExports['action_names'].value;
  _active_nation = Module['_active_nation'] = wasmExports['active_nation'].value;
  _active_nation_word = Module['_active_nation_word'] = wasmExports['active_nation_word'].value;
  _active_palette_offset = Module['_active_palette_offset'] = wasmExports['active_palette_offset'].value;
  _active_palette_segment = Module['_active_palette_segment'] = wasmExports['active_palette_segment'].value;
  _active_unit = Module['_active_unit'] = wasmExports['active_unit'].value;
  _active_unit_render_state = Module['_active_unit_render_state'] = wasmExports['active_unit_render_state'].value;
  _adjacent_owner = Module['_adjacent_owner'] = wasmExports['adjacent_owner'].value;
  _allocation_callback_active = Module['_allocation_callback_active'] = wasmExports['allocation_callback_active'].value;
  _allocation_callback_address = Module['_allocation_callback_address'] = wasmExports['allocation_callback_address'].value;
  _allocation_failed = Module['_allocation_failed'] = wasmExports['allocation_failed'].value;
  _alternate_bombard_sprite = Module['_alternate_bombard_sprite'] = wasmExports['alternate_bombard_sprite'].value;
  _alternate_profession_format = Module['_alternate_profession_format'] = wasmExports['alternate_profession_format'].value;
  _ambush_label = Module['_ambush_label'] = wasmExports['ambush_label'].value;
  _artillery_open_label = Module['_artillery_open_label'] = wasmExports['artillery_open_label'].value;
  _artillery_raid_label = Module['_artillery_raid_label'] = wasmExports['artillery_raid_label'].value;
  _atexit_handler_count = Module['_atexit_handler_count'] = wasmExports['atexit_handler_count'].value;
  _atexit_pending_flag = Module['_atexit_pending_flag'] = wasmExports['atexit_pending_flag'].value;
  _attack_bonus_label = Module['_attack_bonus_label'] = wasmExports['attack_bonus_label'].value;
  _attitude_names = Module['_attitude_names'] = wasmExports['attitude_names'].value;
  _attitudinal_names = Module['_attitudinal_names'] = wasmExports['attitudinal_names'].value;
  _audio_enabled = Module['_audio_enabled'] = wasmExports['audio_enabled'].value;
  _audio_paused = Module['_audio_paused'] = wasmExports['audio_paused'].value;
  _autumn = Module['_autumn'] = wasmExports['autumn'].value;
  _background_height = Module['_background_height'] = wasmExports['background_height'].value;
  _background_offset = Module['_background_offset'] = wasmExports['background_offset'].value;
  _background_segment = Module['_background_segment'] = wasmExports['background_segment'].value;
  _background_stride = Module['_background_stride'] = wasmExports['background_stride'].value;
  _base_firepower_by_side = Module['_base_firepower_by_side'] = wasmExports['base_firepower_by_side'].value;
  _best_adjacent_x = Module['_best_adjacent_x'] = wasmExports['best_adjacent_x'].value;
  _best_adjacent_y = Module['_best_adjacent_y'] = wasmExports['best_adjacent_y'].value;
  _bios_video_mode = Module['_bios_video_mode'] = wasmExports['bios_video_mode'].value;
  _bombard_label = Module['_bombard_label'] = wasmExports['bombard_label'].value;
  _bombard_sprite = Module['_bombard_sprite'] = wasmExports['bombard_sprite'].value;
  _build_date_text = Module['_build_date_text'] = wasmExports['build_date_text'].value;
  _build_version_text = Module['_build_version_text'] = wasmExports['build_version_text'].value;
  _building_cargo_map = Module['_building_cargo_map'] = wasmExports['building_cargo_map'].value;
  _building_category_slots = Module['_building_category_slots'] = wasmExports['building_category_slots'].value;
  _building_hammer_cost_at_offset = Module['_building_hammer_cost_at_offset'] = wasmExports['building_hammer_cost_at_offset'].value;
  _building_name_id_at_offset = Module['_building_name_id_at_offset'] = wasmExports['building_name_id_at_offset'].value;
  _building_type_table = Module['_building_type_table'] = wasmExports['building_type_table'].value;
  _buildingrecord_cargo_map_index_at_offset = Module['_buildingrecord_cargo_map_index_at_offset'] = wasmExports['buildingrecord_cargo_map_index_at_offset'].value;
  _buildingrecord_minimum_population_at_offset = Module['_buildingrecord_minimum_population_at_offset'] = wasmExports['buildingrecord_minimum_population_at_offset'].value;
  _buildingrecord_next_flag_at_offset = Module['_buildingrecord_next_flag_at_offset'] = wasmExports['buildingrecord_next_flag_at_offset'].value;
  _buildingrecord_prerequisite_flag_at_offset = Module['_buildingrecord_prerequisite_flag_at_offset'] = wasmExports['buildingrecord_prerequisite_flag_at_offset'].value;
  _buildingrecord_tool_cost_base_at_offset = Module['_buildingrecord_tool_cost_base_at_offset'] = wasmExports['buildingrecord_tool_cost_base_at_offset'].value;
  _buildingrecord_unclassified_code_02_at_offset = Module['_buildingrecord_unclassified_code_02_at_offset'] = wasmExports['buildingrecord_unclassified_code_02_at_offset'].value;
  _cap_table = Module['_cap_table'] = wasmExports['cap_table'].value;
  _capital_label = Module['_capital_label'] = wasmExports['capital_label'].value;
  _cargo_building_map = Module['_cargo_building_map'] = wasmExports['cargo_building_map'].value;
  _cargo_label = Module['_cargo_label'] = wasmExports['cargo_label'].value;
  _cargo_name_table = Module['_cargo_name_table'] = wasmExports['cargo_name_table'].value;
  _cargo_price_bytes = Module['_cargo_price_bytes'] = wasmExports['cargo_price_bytes'].value;
  _cargo_resource_names = Module['_cargo_resource_names'] = wasmExports['cargo_resource_names'].value;
  _census_active_attack_strength = Module['_census_active_attack_strength'] = wasmExports['census_active_attack_strength'].value;
  _census_alive_count = Module['_census_alive_count'] = wasmExports['census_alive_count'].value;
  _census_armed_ship_count = Module['_census_armed_ship_count'] = wasmExports['census_armed_ship_count'].value;
  _census_colonist_count = Module['_census_colonist_count'] = wasmExports['census_colonist_count'].value;
  _census_colony_population_clamped = Module['_census_colony_population_clamped'] = wasmExports['census_colony_population_clamped'].value;
  _census_flag_b = Module['_census_flag_b'] = wasmExports['census_flag_b'].value;
  _census_flag_c = Module['_census_flag_c'] = wasmExports['census_flag_c'].value;
  _census_owned_colonies = Module['_census_owned_colonies'] = wasmExports['census_owned_colonies'].value;
  _census_royal_credit = Module['_census_royal_credit'] = wasmExports['census_royal_credit'].value;
  _census_ship_capacity = Module['_census_ship_capacity'] = wasmExports['census_ship_capacity'].value;
  _census_ship_count = Module['_census_ship_count'] = wasmExports['census_ship_count'].value;
  _census_threshold = Module['_census_threshold'] = wasmExports['census_threshold'].value;
  _census_total_attack_words = Module['_census_total_attack_words'] = wasmExports['census_total_attack_words'].value;
  _census_unit_type_counts = Module['_census_unit_type_counts'] = wasmExports['census_unit_type_counts'].value;
  _cheat_options_byte = Module['_cheat_options_byte'] = wasmExports['cheat_options_byte'].value;
  _city_search_key = Module['_city_search_key'] = wasmExports['city_search_key'].value;
  _city_search_section = Module['_city_search_section'] = wasmExports['city_search_section'].value;
  _city_search_text = Module['_city_search_text'] = wasmExports['city_search_text'].value;
  _class_name_id_at_offset = Module['_class_name_id_at_offset'] = wasmExports['class_name_id_at_offset'].value;
  _class_value_at_offset = Module['_class_value_at_offset'] = wasmExports['class_value_at_offset'].value;
  _coarse_land_edges = Module['_coarse_land_edges'] = wasmExports['coarse_land_edges'].value;
  _coarse_scores = Module['_coarse_scores'] = wasmExports['coarse_scores'].value;
  _coarse_sea_edges = Module['_coarse_sea_edges'] = wasmExports['coarse_sea_edges'].value;
  _coast_quadrants = Module['_coast_quadrants'] = wasmExports['coast_quadrants'].value;
  _colony_array = Module['_colony_array'] = wasmExports['colony_array'].value;
  _colony_count = Module['_colony_count'] = wasmExports['colony_count'].value;
  _colony_iteration_cursor = Module['_colony_iteration_cursor'] = wasmExports['colony_iteration_cursor'].value;
  _colony_label = Module['_colony_label'] = wasmExports['colony_label'].value;
  _colony_message_names = Module['_colony_message_names'] = wasmExports['colony_message_names'].value;
  _colony_misc_names = Module['_colony_misc_names'] = wasmExports['colony_misc_names'].value;
  _colony_nation_by_offset = Module['_colony_nation_by_offset'] = wasmExports['colony_nation_by_offset'].value;
  _colony_render_mode = Module['_colony_render_mode'] = wasmExports['colony_render_mode'].value;
  _colony_ship_type = Module['_colony_ship_type'] = wasmExports['colony_ship_type'].value;
  _colony_title_names = Module['_colony_title_names'] = wasmExports['colony_title_names'].value;
  _colony_work_slot_count_by_tier = Module['_colony_work_slot_count_by_tier'] = wasmExports['colony_work_slot_count_by_tier'].value;
  _colony_x_coords = Module['_colony_x_coords'] = wasmExports['colony_x_coords'].value;
  _colony_y_coords = Module['_colony_y_coords'] = wasmExports['colony_y_coords'].value;
  _combat_analysis_options = Module['_combat_analysis_options'] = wasmExports['combat_analysis_options'].value;
  _combat_analysis_title = Module['_combat_analysis_title'] = wasmExports['combat_analysis_title'].value;
  _combat_extra_flags_bytes = Module['_combat_extra_flags_bytes'] = wasmExports['combat_extra_flags_bytes'].value;
  _combat_flags_bytes = Module['_combat_flags_bytes'] = wasmExports['combat_flags_bytes'].value;
  _comparison_foreground = Module['_comparison_foreground'] = wasmExports['comparison_foreground'].value;
  _comparison_surface = Module['_comparison_surface'] = wasmExports['comparison_surface'].value;
  _comparison_surface_offset = Module['_comparison_surface_offset'] = wasmExports['comparison_surface_offset'].value;
  _comparison_surface_segment = Module['_comparison_surface_segment'] = wasmExports['comparison_surface_segment'].value;
  _comparison_value_color = Module['_comparison_value_color'] = wasmExports['comparison_value_color'].value;
  _conventional_free_bytes_high = Module['_conventional_free_bytes_high'] = wasmExports['conventional_free_bytes_high'].value;
  _conventional_free_bytes_low = Module['_conventional_free_bytes_low'] = wasmExports['conventional_free_bytes_low'].value;
  _conventional_initial_free_high = Module['_conventional_initial_free_high'] = wasmExports['conventional_initial_free_high'].value;
  _conventional_initial_free_low = Module['_conventional_initial_free_low'] = wasmExports['conventional_initial_free_low'].value;
  _conventional_initialized = Module['_conventional_initialized'] = wasmExports['conventional_initialized'].value;
  _conventional_low_water = Module['_conventional_low_water'] = wasmExports['conventional_low_water'].value;
  _conventional_low_water_high = Module['_conventional_low_water_high'] = wasmExports['conventional_low_water_high'].value;
  _conventional_low_water_low = Module['_conventional_low_water_low'] = wasmExports['conventional_low_water_low'].value;
  _country_flags = Module['_country_flags'] = wasmExports['country_flags'].value;
  _crt_device_hook_signature = Module['_crt_device_hook_signature'] = wasmExports['crt_device_hook_signature'].value;
  _crt_dos_error_byte = Module['_crt_dos_error_byte'] = wasmExports['crt_dos_error_byte'].value;
  _crt_dos_major_version = Module['_crt_dos_major_version'] = wasmExports['crt_dos_major_version'].value;
  _crt_environment_vector_offset = Module['_crt_environment_vector_offset'] = wasmExports['crt_environment_vector_offset'].value;
  _crt_errno_word = Module['_crt_errno_word'] = wasmExports['crt_errno_word'].value;
  _crt_random_state_hi = Module['_crt_random_state_hi'] = wasmExports['crt_random_state_hi'].value;
  _crt_random_state_lo = Module['_crt_random_state_lo'] = wasmExports['crt_random_state_lo'].value;
  _crt_stream_counter = Module['_crt_stream_counter'] = wasmExports['crt_stream_counter'].value;
  _current_colony_flag_id = Module['_current_colony_flag_id'] = wasmExports['current_colony_flag_id'].value;
  _current_colony_id = Module['_current_colony_id'] = wasmExports['current_colony_id'].value;
  _current_colony_id_plus4 = Module['_current_colony_id_plus4'] = wasmExports['current_colony_id_plus4'].value;
  _current_colony_row_ptr = Module['_current_colony_row_ptr'] = wasmExports['current_colony_row_ptr'].value;
  _current_features = Module['_current_features'] = wasmExports['current_features'].value;
  _current_terrain = Module['_current_terrain'] = wasmExports['current_terrain'].value;
  _current_tick = Module['_current_tick'] = wasmExports['current_tick'].value;
  _current_tile_x = Module['_current_tile_x'] = wasmExports['current_tile_x'].value;
  _current_tile_y = Module['_current_tile_y'] = wasmExports['current_tile_y'].value;
  _current_visibility = Module['_current_visibility'] = wasmExports['current_visibility'].value;
  _cursor_blink_deadline = Module['_cursor_blink_deadline'] = wasmExports['cursor_blink_deadline'].value;
  _cursor_button_mask = Module['_cursor_button_mask'] = wasmExports['cursor_button_mask'].value;
  _cursor_game_mode = Module['_cursor_game_mode'] = wasmExports['cursor_game_mode'].value;
  _cursor_hide_entry_offset = Module['_cursor_hide_entry_offset'] = wasmExports['cursor_hide_entry_offset'].value;
  _cursor_nibble_0590 = Module['_cursor_nibble_0590'] = wasmExports['cursor_nibble_0590'].value;
  _cursor_nibble_0592 = Module['_cursor_nibble_0592'] = wasmExports['cursor_nibble_0592'].value;
  _cursor_restore_entry_offset = Module['_cursor_restore_entry_offset'] = wasmExports['cursor_restore_entry_offset'].value;
  _cursor_save_entry_offset = Module['_cursor_save_entry_offset'] = wasmExports['cursor_save_entry_offset'].value;
  _cursor_show_entry_offset = Module['_cursor_show_entry_offset'] = wasmExports['cursor_show_entry_offset'].value;
  _cursor_tile_x = Module['_cursor_tile_x'] = wasmExports['cursor_tile_x'].value;
  _cursor_tile_y = Module['_cursor_tile_y'] = wasmExports['cursor_tile_y'].value;
  _cursor_update_entry_offset = Module['_cursor_update_entry_offset'] = wasmExports['cursor_update_entry_offset'].value;
  _custom_map_flag = Module['_custom_map_flag'] = wasmExports['custom_map_flag'].value;
  _debug_file_91d = Module['_debug_file_91d'] = wasmExports['debug_file_91d'].value;
  _debug_memory_arena = Module['_debug_memory_arena'] = wasmExports['debug_memory_arena'].value;
  _debug_memory_dialog = Module['_debug_memory_dialog'] = wasmExports['debug_memory_dialog'].value;
  _debug_memory_file = Module['_debug_memory_file'] = wasmExports['debug_memory_file'].value;
  _debug_memory_section = Module['_debug_memory_section'] = wasmExports['debug_memory_section'].value;
  _debug_memory_stack = Module['_debug_memory_stack'] = wasmExports['debug_memory_stack'].value;
  _debug_options_file = Module['_debug_options_file'] = wasmExports['debug_options_file'].value;
  _debug_options_section = Module['_debug_options_section'] = wasmExports['debug_options_section'].value;
  _debug_reveal = Module['_debug_reveal'] = wasmExports['debug_reveal'].value;
  _debug_section_922 = Module['_debug_section_922'] = wasmExports['debug_section_922'].value;
  _decimal_zero_padding = Module['_decimal_zero_padding'] = wasmExports['decimal_zero_padding'].value;
  _default_nation_name = Module['_default_nation_name'] = wasmExports['default_nation_name'].value;
  _defender_modifier_low = Module['_defender_modifier_low'] = wasmExports['defender_modifier_low'].value;
  _dialog_active_portrait = Module['_dialog_active_portrait'] = wasmExports['dialog_active_portrait'].value;
  _dialog_background_available = Module['_dialog_background_available'] = wasmExports['dialog_background_available'].value;
  _dialog_buffer_mode = Module['_dialog_buffer_mode'] = wasmExports['dialog_buffer_mode'].value;
  _dialog_character_class = Module['_dialog_character_class'] = wasmExports['dialog_character_class'].value;
  _dialog_choice_mask = Module['_dialog_choice_mask'] = wasmExports['dialog_choice_mask'].value;
  _dialog_choice_prefix = Module['_dialog_choice_prefix'] = wasmExports['dialog_choice_prefix'].value;
  _dialog_color_resource_name = Module['_dialog_color_resource_name'] = wasmExports['dialog_color_resource_name'].value;
  _dialog_default_background_alt_color_low = Module['_dialog_default_background_alt_color_low'] = wasmExports['dialog_default_background_alt_color_low'].value;
  _dialog_default_background_color_low = Module['_dialog_default_background_color_low'] = wasmExports['dialog_default_background_color_low'].value;
  _dialog_default_colors = Module['_dialog_default_colors'] = wasmExports['dialog_default_colors'].value;
  _dialog_default_font_geometry = Module['_dialog_default_font_geometry'] = wasmExports['dialog_default_font_geometry'].value;
  _dialog_default_x = Module['_dialog_default_x'] = wasmExports['dialog_default_x'].value;
  _dialog_default_y__ds_0833 = Module['_dialog_default_y__ds_0833'] = wasmExports['dialog_default_y__ds_0833'].value;
  _dialog_default_y__ds_1F5A = Module['_dialog_default_y__ds_1F5A'] = wasmExports['dialog_default_y__ds_1F5A'].value;
  _dialog_directive_choices_a = Module['_dialog_directive_choices_a'] = wasmExports['dialog_directive_choices_a'].value;
  _dialog_directive_choices_b = Module['_dialog_directive_choices_b'] = wasmExports['dialog_directive_choices_b'].value;
  _dialog_directive_default = Module['_dialog_directive_default'] = wasmExports['dialog_directive_default'].value;
  _dialog_directive_disable_choices = Module['_dialog_directive_disable_choices'] = wasmExports['dialog_directive_disable_choices'].value;
  _dialog_directive_layout = Module['_dialog_directive_layout'] = wasmExports['dialog_directive_layout'].value;
  _dialog_directive_limit = Module['_dialog_directive_limit'] = wasmExports['dialog_directive_limit'].value;
  _dialog_directive_surface = Module['_dialog_directive_surface'] = wasmExports['dialog_directive_surface'].value;
  _dialog_directive_text = Module['_dialog_directive_text'] = wasmExports['dialog_directive_text'].value;
  _dialog_directive_x = Module['_dialog_directive_x'] = wasmExports['dialog_directive_x'].value;
  _dialog_directive_y = Module['_dialog_directive_y'] = wasmExports['dialog_directive_y'].value;
  _dialog_display_flags = Module['_dialog_display_flags'] = wasmExports['dialog_display_flags'].value;
  _dialog_display_flags_word = Module['_dialog_display_flags_word'] = wasmExports['dialog_display_flags_word'].value;
  _dialog_font_kind = Module['_dialog_font_kind'] = wasmExports['dialog_font_kind'].value;
  _dialog_font_offset__ds_1F6C = Module['_dialog_font_offset__ds_1F6C'] = wasmExports['dialog_font_offset__ds_1F6C'].value;
  _dialog_footer_color = Module['_dialog_footer_color'] = wasmExports['dialog_footer_color'].value;
  _dialog_footer_type = Module['_dialog_footer_type'] = wasmExports['dialog_footer_type'].value;
  _dialog_frame_border_color = Module['_dialog_frame_border_color'] = wasmExports['dialog_frame_border_color'].value;
  _dialog_frame_light_color = Module['_dialog_frame_light_color'] = wasmExports['dialog_frame_light_color'].value;
  _dialog_frame_shadow_color = Module['_dialog_frame_shadow_color'] = wasmExports['dialog_frame_shadow_color'].value;
  _dialog_game_section = Module['_dialog_game_section'] = wasmExports['dialog_game_section'].value;
  _dialog_help_requested = Module['_dialog_help_requested'] = wasmExports['dialog_help_requested'].value;
  _dialog_hex_padding = Module['_dialog_hex_padding'] = wasmExports['dialog_hex_padding'].value;
  _dialog_input_cursor_suffix = Module['_dialog_input_cursor_suffix'] = wasmExports['dialog_input_cursor_suffix'].value;
  _dialog_input_suffix = Module['_dialog_input_suffix'] = wasmExports['dialog_input_suffix'].value;
  _dialog_input_width_sample = Module['_dialog_input_width_sample'] = wasmExports['dialog_input_width_sample'].value;
  _dialog_key_colonyoptions_a6d = Module['_dialog_key_colonyoptions_a6d'] = wasmExports['dialog_key_colonyoptions_a6d'].value;
  _dialog_key_dosyes_b8b = Module['_dialog_key_dosyes_b8b'] = wasmExports['dialog_key_dosyes_b8b'].value;
  _dialog_key_europenotleave_97b = Module['_dialog_key_europenotleave_97b'] = wasmExports['dialog_key_europenotleave_97b'].value;
  _dialog_key_europenotleave_a1e = Module['_dialog_key_europenotleave_a1e'] = wasmExports['dialog_key_europenotleave_a1e'].value;
  _dialog_key_gameoptions_a61 = Module['_dialog_key_gameoptions_a61'] = wasmExports['dialog_key_gameoptions_a61'].value;
  _dialog_key_nocity_a5a = Module['_dialog_key_nocity_a5a'] = wasmExports['dialog_key_nocity_a5a'].value;
  _dialog_key_override_active = Module['_dialog_key_override_active'] = wasmExports['dialog_key_override_active'].value;
  _dialog_key_override_extra = Module['_dialog_key_override_extra'] = wasmExports['dialog_key_override_extra'].value;
  _dialog_key_soundoptions_a7b = Module['_dialog_key_soundoptions_a7b'] = wasmExports['dialog_key_soundoptions_a7b'].value;
  _dialog_key_suredisband_a01 = Module['_dialog_key_suredisband_a01'] = wasmExports['dialog_key_suredisband_a01'].value;
  _dialog_key_suredisband_a0d = Module['_dialog_key_suredisband_a0d'] = wasmExports['dialog_key_suredisband_a0d'].value;
  _dialog_key_toomanycolonies_9e5 = Module['_dialog_key_toomanycolonies_9e5'] = wasmExports['dialog_key_toomanycolonies_9e5'].value;
  _dialog_king_animation = Module['_dialog_king_animation'] = wasmExports['dialog_king_animation'].value;
  _dialog_king_deadline = Module['_dialog_king_deadline'] = wasmExports['dialog_king_deadline'].value;
  _dialog_king_frame = Module['_dialog_king_frame'] = wasmExports['dialog_king_frame'].value;
  _dialog_literal_percent = Module['_dialog_literal_percent'] = wasmExports['dialog_literal_percent'].value;
  _dialog_markup_chars = Module['_dialog_markup_chars'] = wasmExports['dialog_markup_chars'].value;
  _dialog_mouse_button_held = Module['_dialog_mouse_button_held'] = wasmExports['dialog_mouse_button_held'].value;
  _dialog_mouse_clicked = Module['_dialog_mouse_clicked'] = wasmExports['dialog_mouse_clicked'].value;
  _dialog_mouse_enabled = Module['_dialog_mouse_enabled'] = wasmExports['dialog_mouse_enabled'].value;
  _dialog_mouse_right_button = Module['_dialog_mouse_right_button'] = wasmExports['dialog_mouse_right_button'].value;
  _dialog_mouse_visible = Module['_dialog_mouse_visible'] = wasmExports['dialog_mouse_visible'].value;
  _dialog_mouse_x = Module['_dialog_mouse_x'] = wasmExports['dialog_mouse_x'].value;
  _dialog_mouse_y = Module['_dialog_mouse_y'] = wasmExports['dialog_mouse_y'].value;
  _dialog_number_values = Module['_dialog_number_values'] = wasmExports['dialog_number_values'].value;
  _dialog_numeric_default_text = Module['_dialog_numeric_default_text'] = wasmExports['dialog_numeric_default_text'].value;
  _dialog_numeric_widget = Module['_dialog_numeric_widget'] = wasmExports['dialog_numeric_widget'].value;
  _dialog_palette_mode = Module['_dialog_palette_mode'] = wasmExports['dialog_palette_mode'].value;
  _dialog_palette_pending = Module['_dialog_palette_pending'] = wasmExports['dialog_palette_pending'].value;
  _dialog_palette_redirect_offset = Module['_dialog_palette_redirect_offset'] = wasmExports['dialog_palette_redirect_offset'].value;
  _dialog_palette_redirect_segment = Module['_dialog_palette_redirect_segment'] = wasmExports['dialog_palette_redirect_segment'].value;
  _dialog_placeholder_country = Module['_dialog_placeholder_country'] = wasmExports['dialog_placeholder_country'].value;
  _dialog_placeholder_hex = Module['_dialog_placeholder_hex'] = wasmExports['dialog_placeholder_hex'].value;
  _dialog_placeholder_number = Module['_dialog_placeholder_number'] = wasmExports['dialog_placeholder_number'].value;
  _dialog_placeholder_string = Module['_dialog_placeholder_string'] = wasmExports['dialog_placeholder_string'].value;
  _dialog_placeholder_year = Module['_dialog_placeholder_year'] = wasmExports['dialog_placeholder_year'].value;
  _dialog_portrait_animation_suffix = Module['_dialog_portrait_animation_suffix'] = wasmExports['dialog_portrait_animation_suffix'].value;
  _dialog_primary_context = Module['_dialog_primary_context'] = wasmExports['dialog_primary_context'].value;
  _dialog_primary_context_low = Module['_dialog_primary_context_low'] = wasmExports['dialog_primary_context_low'].value;
  _dialog_render_mode = Module['_dialog_render_mode'] = wasmExports['dialog_render_mode'].value;
  _dialog_restore_suppressed = Module['_dialog_restore_suppressed'] = wasmExports['dialog_restore_suppressed'].value;
  _dialog_saved_surface = Module['_dialog_saved_surface'] = wasmExports['dialog_saved_surface'].value;
  _dialog_secondary_context = Module['_dialog_secondary_context'] = wasmExports['dialog_secondary_context'].value;
  _dialog_source = Module['_dialog_source'] = wasmExports['dialog_source'].value;
  _dialog_source_kind = Module['_dialog_source_kind'] = wasmExports['dialog_source_kind'].value;
  _dialog_special_mode = Module['_dialog_special_mode'] = wasmExports['dialog_special_mode'].value;
  _dialog_string_slots = Module['_dialog_string_slots'] = wasmExports['dialog_string_slots'].value;
  _dialog_surface_handle = Module['_dialog_surface_handle'] = wasmExports['dialog_surface_handle'].value;
  _dialog_surface_handle_high = Module['_dialog_surface_handle_high'] = wasmExports['dialog_surface_handle_high'].value;
  _dialog_surface_handle_low = Module['_dialog_surface_handle_low'] = wasmExports['dialog_surface_handle_low'].value;
  _dialog_surface_height = Module['_dialog_surface_height'] = wasmExports['dialog_surface_height'].value;
  _dialog_surface_offset = Module['_dialog_surface_offset'] = wasmExports['dialog_surface_offset'].value;
  _dialog_surface_segment = Module['_dialog_surface_segment'] = wasmExports['dialog_surface_segment'].value;
  _dialog_surface_stride = Module['_dialog_surface_stride'] = wasmExports['dialog_surface_stride'].value;
  _dialog_tertiary_context = Module['_dialog_tertiary_context'] = wasmExports['dialog_tertiary_context'].value;
  _dialog_text_filename = Module['_dialog_text_filename'] = wasmExports['dialog_text_filename'].value;
  _dialog_timed_exit = Module['_dialog_timed_exit'] = wasmExports['dialog_timed_exit'].value;
  _dialog_unit_hint_pending = Module['_dialog_unit_hint_pending'] = wasmExports['dialog_unit_hint_pending'].value;
  _dialog_word_separator = Module['_dialog_word_separator'] = wasmExports['dialog_word_separator'].value;
  _difficulty = Module['_difficulty'] = wasmExports['difficulty'].value;
  _difficulty_format_bytes = Module['_difficulty_format_bytes'] = wasmExports['difficulty_format_bytes'].value;
  _difficulty_names = Module['_difficulty_names'] = wasmExports['difficulty_names'].value;
  _display_lookup_a_primary = Module['_display_lookup_a_primary'] = wasmExports['display_lookup_a_primary'].value;
  _display_lookup_a_secondary = Module['_display_lookup_a_secondary'] = wasmExports['display_lookup_a_secondary'].value;
  _display_lookup_b_primary = Module['_display_lookup_b_primary'] = wasmExports['display_lookup_b_primary'].value;
  _display_lookup_b_secondary = Module['_display_lookup_b_secondary'] = wasmExports['display_lookup_b_secondary'].value;
  _display_lookup_primary_index = Module['_display_lookup_primary_index'] = wasmExports['display_lookup_primary_index'].value;
  _display_lookup_secondary_index = Module['_display_lookup_secondary_index'] = wasmExports['display_lookup_secondary_index'].value;
  _drake_label = Module['_drake_label'] = wasmExports['drake_label'].value;
  _draw_origin_x = Module['_draw_origin_x'] = wasmExports['draw_origin_x'].value;
  _draw_origin_y = Module['_draw_origin_y'] = wasmExports['draw_origin_y'].value;
  _draw_rect_bottom = Module['_draw_rect_bottom'] = wasmExports['draw_rect_bottom'].value;
  _draw_rect_left = Module['_draw_rect_left'] = wasmExports['draw_rect_left'].value;
  _draw_rect_right = Module['_draw_rect_right'] = wasmExports['draw_rect_right'].value;
  _draw_rect_top = Module['_draw_rect_top'] = wasmExports['draw_rect_top'].value;
  _driver_setup_flag = Module['_driver_setup_flag'] = wasmExports['driver_setup_flag'].value;
  _ds_832e_word = Module['_ds_832e_word'] = wasmExports['ds_832e_word'].value;
  _ds_853e_word = Module['_ds_853e_word'] = wasmExports['ds_853e_word'].value;
  _ds_8540_word = Module['_ds_8540_word'] = wasmExports['ds_8540_word'].value;
  _europe_label_names = Module['_europe_label_names'] = wasmExports['europe_label_names'].value;
  _extended_free_bytes_high = Module['_extended_free_bytes_high'] = wasmExports['extended_free_bytes_high'].value;
  _extended_free_bytes_low = Module['_extended_free_bytes_low'] = wasmExports['extended_free_bytes_low'].value;
  _extended_initial_free_high = Module['_extended_initial_free_high'] = wasmExports['extended_initial_free_high'].value;
  _extended_initial_free_low = Module['_extended_initial_free_low'] = wasmExports['extended_initial_free_low'].value;
  _extended_initialized = Module['_extended_initialized'] = wasmExports['extended_initialized'].value;
  _extended_low_water = Module['_extended_low_water'] = wasmExports['extended_low_water'].value;
  _extended_low_water_high = Module['_extended_low_water_high'] = wasmExports['extended_low_water_high'].value;
  _extended_low_water_low = Module['_extended_low_water_low'] = wasmExports['extended_low_water_low'].value;
  _extra_game_flags = Module['_extra_game_flags'] = wasmExports['extra_game_flags'].value;
  _father_category_names = Module['_father_category_names'] = wasmExports['father_category_names'].value;
  _father_first_nation = Module['_father_first_nation'] = wasmExports['father_first_nation'].value;
  _father_name_id_at_offset = Module['_father_name_id_at_offset'] = wasmExports['father_name_id_at_offset'].value;
  _father_names_by_offset = Module['_father_names_by_offset'] = wasmExports['father_names_by_offset'].value;
  _father_owners = Module['_father_owners'] = wasmExports['father_owners'].value;
  _fatigue_label = Module['_fatigue_label'] = wasmExports['fatigue_label'].value;
  _feature_cursor_offset = Module['_feature_cursor_offset'] = wasmExports['feature_cursor_offset'].value;
  _feature_cursor_segment = Module['_feature_cursor_segment'] = wasmExports['feature_cursor_segment'].value;
  _feature_layer_offset = Module['_feature_layer_offset'] = wasmExports['feature_layer_offset'].value;
  _feature_layer_segment = Module['_feature_layer_segment'] = wasmExports['feature_layer_segment'].value;
  _field_fishing_yield = Module['_field_fishing_yield'] = wasmExports['field_fishing_yield'].value;
  _fleet_count_a_by_offset = Module['_fleet_count_a_by_offset'] = wasmExports['fleet_count_a_by_offset'].value;
  _fleet_count_b_by_offset = Module['_fleet_count_b_by_offset'] = wasmExports['fleet_count_b_by_offset'].value;
  _foreign_force_counts = Module['_foreign_force_counts'] = wasmExports['foreign_force_counts'].value;
  _fortified_label = Module['_fortified_label'] = wasmExports['fortified_label'].value;
  _founding_fathers = Module['_founding_fathers'] = wasmExports['founding_fathers'].value;
  _game_active_word = Module['_game_active_word'] = wasmExports['game_active_word'].value;
  _game_options_low_byte = Module['_game_options_low_byte'] = wasmExports['game_options_low_byte'].value;
  _game_random_seed = Module['_game_random_seed'] = wasmExports['game_random_seed'].value;
  _game_year = Module['_game_year'] = wasmExports['game_year'].value;
  _gfx_clip_bottom = Module['_gfx_clip_bottom'] = wasmExports['gfx_clip_bottom'].value;
  _gfx_clip_left = Module['_gfx_clip_left'] = wasmExports['gfx_clip_left'].value;
  _gfx_clip_right = Module['_gfx_clip_right'] = wasmExports['gfx_clip_right'].value;
  _gfx_clip_top = Module['_gfx_clip_top'] = wasmExports['gfx_clip_top'].value;
  _grid_offset_x = Module['_grid_offset_x'] = wasmExports['grid_offset_x'].value;
  _grid_offset_y = Module['_grid_offset_y'] = wasmExports['grid_offset_y'].value;
  _head_base = Module['_head_base'] = wasmExports['head_base'].value;
  _hide_resources = Module['_hide_resources'] = wasmExports['hide_resources'].value;
  _hint_flags = Module['_hint_flags'] = wasmExports['hint_flags'].value;
  _home_port_names = Module['_home_port_names'] = wasmExports['home_port_names'].value;
  _independence_ally = Module['_independence_ally'] = wasmExports['independence_ally'].value;
  _indianforest_key = Module['_indianforest_key'] = wasmExports['indianforest_key'].value;
  _indianforest_msg_951 = Module['_indianforest_msg_951'] = wasmExports['indianforest_msg_951'].value;
  _indianroad_key = Module['_indianroad_key'] = wasmExports['indianroad_key'].value;
  _indianroad_msg_96f = Module['_indianroad_msg_96f'] = wasmExports['indianroad_msg_96f'].value;
  _info_resource_names = Module['_info_resource_names'] = wasmExports['info_resource_names'].value;
  _intro_display_restore = Module['_intro_display_restore'] = wasmExports['intro_display_restore'].value;
  _intro_style_accent = Module['_intro_style_accent'] = wasmExports['intro_style_accent'].value;
  _intro_style_background = Module['_intro_style_background'] = wasmExports['intro_style_background'].value;
  _intro_style_border = Module['_intro_style_border'] = wasmExports['intro_style_border'].value;
  _intro_style_primary = Module['_intro_style_primary'] = wasmExports['intro_style_primary'].value;
  _intro_style_secondary = Module['_intro_style_secondary'] = wasmExports['intro_style_secondary'].value;
  _intro_text_bottom = Module['_intro_text_bottom'] = wasmExports['intro_text_bottom'].value;
  _intro_text_right = Module['_intro_text_right'] = wasmExports['intro_text_right'].value;
  _intro_text_width = Module['_intro_text_width'] = wasmExports['intro_text_width'].value;
  _intro_text_x = Module['_intro_text_x'] = wasmExports['intro_text_x'].value;
  _intro_text_y = Module['_intro_text_y'] = wasmExports['intro_text_y'].value;
  _king_portrait_key = Module['_king_portrait_key'] = wasmExports['king_portrait_key'].value;
  _land_neighbor_count = Module['_land_neighbor_count'] = wasmExports['land_neighbor_count'].value;
  _land_neighbor_mask = Module['_land_neighbor_mask'] = wasmExports['land_neighbor_mask'].value;
  _last_save_filename = Module['_last_save_filename'] = wasmExports['last_save_filename'].value;
  _level_name_a_at_offset = Module['_level_name_a_at_offset'] = wasmExports['level_name_a_at_offset'].value;
  _level_name_b_at_offset = Module['_level_name_b_at_offset'] = wasmExports['level_name_b_at_offset'].value;
  _level_name_c_at_offset = Module['_level_name_c_at_offset'] = wasmExports['level_name_c_at_offset'].value;
  _load_error_key = Module['_load_error_key'] = wasmExports['load_error_key'].value;
  _load_good_key = Module['_load_good_key'] = wasmExports['load_good_key'].value;
  _load_not_key = Module['_load_not_key'] = wasmExports['load_not_key'].value;
  _load_old_key = Module['_load_old_key'] = wasmExports['load_old_key'].value;
  _load_size_key = Module['_load_size_key'] = wasmExports['load_size_key'].value;
  _local_map_layers = Module['_local_map_layers'] = wasmExports['local_map_layers'].value;
  _local_scores = Module['_local_scores'] = wasmExports['local_scores'].value;
  _map_animation_x = Module['_map_animation_x'] = wasmExports['map_animation_x'].value;
  _map_animation_y = Module['_map_animation_y'] = wasmExports['map_animation_y'].value;
  _map_buffer_height = Module['_map_buffer_height'] = wasmExports['map_buffer_height'].value;
  _map_buffer_width = Module['_map_buffer_width'] = wasmExports['map_buffer_width'].value;
  _map_dirty_flag = Module['_map_dirty_flag'] = wasmExports['map_dirty_flag'].value;
  _map_generation_error_code = Module['_map_generation_error_code'] = wasmExports['map_generation_error_code'].value;
  _map_layer_bytes_high = Module['_map_layer_bytes_high'] = wasmExports['map_layer_bytes_high'].value;
  _map_layer_bytes_low = Module['_map_layer_bytes_low'] = wasmExports['map_layer_bytes_low'].value;
  _map_margin = Module['_map_margin'] = wasmExports['map_margin'].value;
  _map_mask_layer_offset = Module['_map_mask_layer_offset'] = wasmExports['map_mask_layer_offset'].value;
  _map_mask_layer_segment = Module['_map_mask_layer_segment'] = wasmExports['map_mask_layer_segment'].value;
  _map_pixel_height = Module['_map_pixel_height'] = wasmExports['map_pixel_height'].value;
  _map_pixel_width = Module['_map_pixel_width'] = wasmExports['map_pixel_width'].value;
  _map_scale = Module['_map_scale'] = wasmExports['map_scale'].value;
  _map_size_x = Module['_map_size_x'] = wasmExports['map_size_x'].value;
  _map_size_y = Module['_map_size_y'] = wasmExports['map_size_y'].value;
  _map_surface = Module['_map_surface'] = wasmExports['map_surface'].value;
  _map_terrain_layer_offset = Module['_map_terrain_layer_offset'] = wasmExports['map_terrain_layer_offset'].value;
  _map_terrain_layer_segment = Module['_map_terrain_layer_segment'] = wasmExports['map_terrain_layer_segment'].value;
  _map_visitor_layer_offset = Module['_map_visitor_layer_offset'] = wasmExports['map_visitor_layer_offset'].value;
  _map_visitor_layer_segment = Module['_map_visitor_layer_segment'] = wasmExports['map_visitor_layer_segment'].value;
  _map_zoom = Module['_map_zoom'] = wasmExports['map_zoom'].value;
  _map_zoom_byte = Module['_map_zoom_byte'] = wasmExports['map_zoom_byte'].value;
  _mayor_portrait_key = Module['_mayor_portrait_key'] = wasmExports['mayor_portrait_key'].value;
  _memory_request_bytes = Module['_memory_request_bytes'] = wasmExports['memory_request_bytes'].value;
  _menu_dialog_offset = Module['_menu_dialog_offset'] = wasmExports['menu_dialog_offset'].value;
  _menu_dialog_segment = Module['_menu_dialog_segment'] = wasmExports['menu_dialog_segment'].value;
  _menu_font_offset = Module['_menu_font_offset'] = wasmExports['menu_font_offset'].value;
  _menu_font_segment = Module['_menu_font_segment'] = wasmExports['menu_font_segment'].value;
  _menu_separator_a2 = Module['_menu_separator_a2'] = wasmExports['menu_separator_a2'].value;
  _menu_separator_a3 = Module['_menu_separator_a3'] = wasmExports['menu_separator_a3'].value;
  _mercenary_force_counts = Module['_mercenary_force_counts'] = wasmExports['mercenary_force_counts'].value;
  _mercenary_nation = Module['_mercenary_nation'] = wasmExports['mercenary_nation'].value;
  _minimap_colors = Module['_minimap_colors'] = wasmExports['minimap_colors'].value;
  _minimap_left = Module['_minimap_left'] = wasmExports['minimap_left'].value;
  _minimap_palette_bank1 = Module['_minimap_palette_bank1'] = wasmExports['minimap_palette_bank1'].value;
  _minimap_palette_bank2 = Module['_minimap_palette_bank2'] = wasmExports['minimap_palette_bank2'].value;
  _minimap_surface = Module['_minimap_surface'] = wasmExports['minimap_surface'].value;
  _minimap_top = Module['_minimap_top'] = wasmExports['minimap_top'].value;
  _misc_resource_names = Module['_misc_resource_names'] = wasmExports['misc_resource_names'].value;
  _mission_names = Module['_mission_names'] = wasmExports['mission_names'].value;
  _mission_notification_descriptor = Module['_mission_notification_descriptor'] = wasmExports['mission_notification_descriptor'].value;
  _mission_portrait_key = Module['_mission_portrait_key'] = wasmExports['mission_portrait_key'].value;
  _mouse_any_event = Module['_mouse_any_event'] = wasmExports['mouse_any_event'].value;
  _mouse_button_selector = Module['_mouse_button_selector'] = wasmExports['mouse_button_selector'].value;
  _mouse_button_state = Module['_mouse_button_state'] = wasmExports['mouse_button_state'].value;
  _mouse_capture_busy = Module['_mouse_capture_busy'] = wasmExports['mouse_capture_busy'].value;
  _mouse_click_event = Module['_mouse_click_event'] = wasmExports['mouse_click_event'].value;
  _mouse_deferred_dirty = Module['_mouse_deferred_dirty'] = wasmExports['mouse_deferred_dirty'].value;
  _mouse_deferred_mode = Module['_mouse_deferred_mode'] = wasmExports['mouse_deferred_mode'].value;
  _mouse_enabled = Module['_mouse_enabled'] = wasmExports['mouse_enabled'].value;
  _mouse_input_changed = Module['_mouse_input_changed'] = wasmExports['mouse_input_changed'].value;
  _mouse_new_press = Module['_mouse_new_press'] = wasmExports['mouse_new_press'].value;
  _mouse_pressed_latch = Module['_mouse_pressed_latch'] = wasmExports['mouse_pressed_latch'].value;
  _mouse_previous_buttons = Module['_mouse_previous_buttons'] = wasmExports['mouse_previous_buttons'].value;
  _mouse_sample_tick = Module['_mouse_sample_tick'] = wasmExports['mouse_sample_tick'].value;
  _mouse_x = Module['_mouse_x'] = wasmExports['mouse_x'].value;
  _mouse_y = Module['_mouse_y'] = wasmExports['mouse_y'].value;
  _music_change_pending = Module['_music_change_pending'] = wasmExports['music_change_pending'].value;
  _music_key_a92 = Module['_music_key_a92'] = wasmExports['music_key_a92'].value;
  _music_key_aa3 = Module['_music_key_aa3'] = wasmExports['music_key_aa3'].value;
  _music_key_ab0 = Module['_music_key_ab0'] = wasmExports['music_key_ab0'].value;
  _music_next_era = Module['_music_next_era'] = wasmExports['music_next_era'].value;
  _music_tempo = Module['_music_tempo'] = wasmExports['music_tempo'].value;
  _music_tick_flag = Module['_music_tick_flag'] = wasmExports['music_tick_flag'].value;
  _music_track = Module['_music_track'] = wasmExports['music_track'].value;
  _muskets_label = Module['_muskets_label'] = wasmExports['muskets_label'].value;
  _nation_abbreviation_names = Module['_nation_abbreviation_names'] = wasmExports['nation_abbreviation_names'].value;
  _nation_adjective_ids = Module['_nation_adjective_ids'] = wasmExports['nation_adjective_ids'].value;
  _nation_attack_total_by_offset = Module['_nation_attack_total_by_offset'] = wasmExports['nation_attack_total_by_offset'].value;
  _nation_avg_colony_pop_by_offset = Module['_nation_avg_colony_pop_by_offset'] = wasmExports['nation_avg_colony_pop_by_offset'].value;
  _nation_colors = Module['_nation_colors'] = wasmExports['nation_colors'].value;
  _nation_display_words = Module['_nation_display_words'] = wasmExports['nation_display_words'].value;
  _nation_flags_by_offset = Module['_nation_flags_by_offset'] = wasmExports['nation_flags_by_offset'].value;
  _nation_intro_key = Module['_nation_intro_key'] = wasmExports['nation_intro_key'].value;
  _nation_leader_key = Module['_nation_leader_key'] = wasmExports['nation_leader_key'].value;
  _nation_multi_key = Module['_nation_multi_key'] = wasmExports['nation_multi_key'].value;
  _nation_multi_select_mask = Module['_nation_multi_select_mask'] = wasmExports['nation_multi_select_mask'].value;
  _nation_name_ids = Module['_nation_name_ids'] = wasmExports['nation_name_ids'].value;
  _nation_names_2ba2 = Module['_nation_names_2ba2'] = wasmExports['nation_names_2ba2'].value;
  _nation_peace_timer = Module['_nation_peace_timer'] = wasmExports['nation_peace_timer'].value;
  _nation_personality_at_offset = Module['_nation_personality_at_offset'] = wasmExports['nation_personality_at_offset'].value;
  _nation_personality_second_at_offset = Module['_nation_personality_second_at_offset'] = wasmExports['nation_personality_second_at_offset'].value;
  _nation_personality_third_at_offset = Module['_nation_personality_third_at_offset'] = wasmExports['nation_personality_third_at_offset'].value;
  _nation_rebel_pct_by_offset = Module['_nation_rebel_pct_by_offset'] = wasmExports['nation_rebel_pct_by_offset'].value;
  _nation_status_byte = Module['_nation_status_byte'] = wasmExports['nation_status_byte'].value;
  _nation_view_records = Module['_nation_view_records'] = wasmExports['nation_view_records'].value;
  _native_flags_by_offset = Module['_native_flags_by_offset'] = wasmExports['native_flags_by_offset'].value;
  _native_portrait_key = Module['_native_portrait_key'] = wasmExports['native_portrait_key'].value;
  _native_tech_level_by_offset = Module['_native_tech_level_by_offset'] = wasmExports['native_tech_level_by_offset'].value;
  _nearest_colony_distance = Module['_nearest_colony_distance'] = wasmExports['nearest_colony_distance'].value;
  _neighbor_dx4 = Module['_neighbor_dx4'] = wasmExports['neighbor_dx4'].value;
  _neighbor_dx8 = Module['_neighbor_dx8'] = wasmExports['neighbor_dx8'].value;
  _neighbor_dy4 = Module['_neighbor_dy4'] = wasmExports['neighbor_dy4'].value;
  _neighbor_dy8 = Module['_neighbor_dy8'] = wasmExports['neighbor_dy8'].value;
  _neighbor_max = Module['_neighbor_max'] = wasmExports['neighbor_max'].value;
  _neighbor_min = Module['_neighbor_min'] = wasmExports['neighbor_min'].value;
  _nibble_table_base = Module['_nibble_table_base'] = wasmExports['nibble_table_base'].value;
  _normalized_terrain = Module['_normalized_terrain'] = wasmExports['normalized_terrain'].value;
  _numeric_prefix_char_class = Module['_numeric_prefix_char_class'] = wasmExports['numeric_prefix_char_class'].value;
  _occupation_building_chain_slot = Module['_occupation_building_chain_slot'] = wasmExports['occupation_building_chain_slot'].value;
  _ocean_event_flag = Module['_ocean_event_flag'] = wasmExports['ocean_event_flag'].value;
  _opening_display_rows = Module['_opening_display_rows'] = wasmExports['opening_display_rows'].value;
  _opening_display_stride = Module['_opening_display_stride'] = wasmExports['opening_display_stride'].value;
  _order_active_nation = Module['_order_active_nation'] = wasmExports['order_active_nation'].value;
  _order_hotkeys = Module['_order_hotkeys'] = wasmExports['order_hotkeys'].value;
  _order_names = Module['_order_names'] = wasmExports['order_names'].value;
  _ov25_allocation_high = Module['_ov25_allocation_high'] = wasmExports['ov25_allocation_high'].value;
  _ov25_allocation_low = Module['_ov25_allocation_low'] = wasmExports['ov25_allocation_low'].value;
  _ov25_area = Module['_ov25_area'] = wasmExports['ov25_area'].value;
  _ov25_area_high = Module['_ov25_area_high'] = wasmExports['ov25_area_high'].value;
  _ov25_area_low = Module['_ov25_area_low'] = wasmExports['ov25_area_low'].value;
  _ov25_artwork = Module['_ov25_artwork'] = wasmExports['ov25_artwork'].value;
  _ov25_colon_customization = Module['_ov25_colon_customization'] = wasmExports['ov25_colon_customization'].value;
  _ov25_colon_difficulty = Module['_ov25_colon_difficulty'] = wasmExports['ov25_colon_difficulty'].value;
  _ov25_colon_nation = Module['_ov25_colon_nation'] = wasmExports['ov25_colon_nation'].value;
  _ov25_config_filename = Module['_ov25_config_filename'] = wasmExports['ov25_config_filename'].value;
  _ov25_config_read_mode = Module['_ov25_config_read_mode'] = wasmExports['ov25_config_read_mode'].value;
  _ov25_config_words = Module['_ov25_config_words'] = wasmExports['ov25_config_words'].value;
  _ov25_ctype = Module['_ov25_ctype'] = wasmExports['ov25_ctype'].value;
  _ov25_custom_choice_ids = Module['_ov25_custom_choice_ids'] = wasmExports['ov25_custom_choice_ids'].value;
  _ov25_custom_choices = Module['_ov25_custom_choices'] = wasmExports['ov25_custom_choices'].value;
  _ov25_custom_title_ids = Module['_ov25_custom_title_ids'] = wasmExports['ov25_custom_title_ids'].value;
  _ov25_customize_asset = Module['_ov25_customize_asset'] = wasmExports['ov25_customize_asset'].value;
  _ov25_customize_heading = Module['_ov25_customize_heading'] = wasmExports['ov25_customize_heading'].value;
  _ov25_default_exe = Module['_ov25_default_exe'] = wasmExports['ov25_default_exe'].value;
  _ov25_difficulty_asset = Module['_ov25_difficulty_asset'] = wasmExports['ov25_difficulty_asset'].value;
  _ov25_difficulty_description_ids = Module['_ov25_difficulty_description_ids'] = wasmExports['ov25_difficulty_description_ids'].value;
  _ov25_difficulty_dialog = Module['_ov25_difficulty_dialog'] = wasmExports['ov25_difficulty_dialog'].value;
  _ov25_difficulty_heading_ids = Module['_ov25_difficulty_heading_ids'] = wasmExports['ov25_difficulty_heading_ids'].value;
  _ov25_difficulty_title_ids = Module['_ov25_difficulty_title_ids'] = wasmExports['ov25_difficulty_title_ids'].value;
  _ov25_dimensions = Module['_ov25_dimensions'] = wasmExports['ov25_dimensions'].value;
  _ov25_env_multi = Module['_ov25_env_multi'] = wasmExports['ov25_env_multi'].value;
  _ov25_env_name = Module['_ov25_env_name'] = wasmExports['ov25_env_name'].value;
  _ov25_exit_format = Module['_ov25_exit_format'] = wasmExports['ov25_exit_format'].value;
  _ov25_exit_value = Module['_ov25_exit_value'] = wasmExports['ov25_exit_value'].value;
  _ov25_game_dialog = Module['_ov25_game_dialog'] = wasmExports['ov25_game_dialog'].value;
  _ov25_large_map = Module['_ov25_large_map'] = wasmExports['ov25_large_map'].value;
  _ov25_layer_handle_words = Module['_ov25_layer_handle_words'] = wasmExports['ov25_layer_handle_words'].value;
  _ov25_layer_height = Module['_ov25_layer_height'] = wasmExports['ov25_layer_height'].value;
  _ov25_layer_width = Module['_ov25_layer_width'] = wasmExports['ov25_layer_width'].value;
  _ov25_locale_path = Module['_ov25_locale_path'] = wasmExports['ov25_locale_path'].value;
  _ov25_map_error = Module['_ov25_map_error'] = wasmExports['ov25_map_error'].value;
  _ov25_map_filename = Module['_ov25_map_filename'] = wasmExports['ov25_map_filename'].value;
  _ov25_map_layers = Module['_ov25_map_layers'] = wasmExports['ov25_map_layers'].value;
  _ov25_map_probe_mode = Module['_ov25_map_probe_mode'] = wasmExports['ov25_map_probe_mode'].value;
  _ov25_map_read_mode = Module['_ov25_map_read_mode'] = wasmExports['ov25_map_read_mode'].value;
  _ov25_map_skip_file = Module['_ov25_map_skip_file'] = wasmExports['ov25_map_skip_file'].value;
  _ov25_map_version = Module['_ov25_map_version'] = wasmExports['ov25_map_version'].value;
  _ov25_map_write_mode = Module['_ov25_map_write_mode'] = wasmExports['ov25_map_write_mode'].value;
  _ov25_menu_cursor = Module['_ov25_menu_cursor'] = wasmExports['ov25_menu_cursor'].value;
  _ov25_multi_nations = Module['_ov25_multi_nations'] = wasmExports['ov25_multi_nations'].value;
  _ov25_nation_colors = Module['_ov25_nation_colors'] = wasmExports['ov25_nation_colors'].value;
  _ov25_nation_count_setting = Module['_ov25_nation_count_setting'] = wasmExports['ov25_nation_count_setting'].value;
  _ov25_nation_description_ids = Module['_ov25_nation_description_ids'] = wasmExports['ov25_nation_description_ids'].value;
  _ov25_nation_dialog = Module['_ov25_nation_dialog'] = wasmExports['ov25_nation_dialog'].value;
  _ov25_nation_heading_ids = Module['_ov25_nation_heading_ids'] = wasmExports['ov25_nation_heading_ids'].value;
  _ov25_nation_title_ids = Module['_ov25_nation_title_ids'] = wasmExports['ov25_nation_title_ids'].value;
  _ov25_nations_asset = Module['_ov25_nations_asset'] = wasmExports['ov25_nations_asset'].value;
  _ov25_option_d_byte = Module['_ov25_option_d_byte'] = wasmExports['ov25_option_d_byte'].value;
  _ov25_option_d_word = Module['_ov25_option_d_word'] = wasmExports['ov25_option_d_word'].value;
  _ov25_option_l = Module['_ov25_option_l'] = wasmExports['ov25_option_l'].value;
  _ov25_option_m = Module['_ov25_option_m'] = wasmExports['ov25_option_m'].value;
  _ov25_option_o = Module['_ov25_option_o'] = wasmExports['ov25_option_o'].value;
  _ov25_option_p = Module['_ov25_option_p'] = wasmExports['ov25_option_p'].value;
  _ov25_option_prefixes = Module['_ov25_option_prefixes'] = wasmExports['ov25_option_prefixes'].value;
  _ov25_option_v = Module['_ov25_option_v'] = wasmExports['ov25_option_v'].value;
  _ov25_option_z = Module['_ov25_option_z'] = wasmExports['ov25_option_z'].value;
  _ov25_path_buffer = Module['_ov25_path_buffer'] = wasmExports['ov25_path_buffer'].value;
  _ov25_prompt_id = Module['_ov25_prompt_id'] = wasmExports['ov25_prompt_id'].value;
  _ov25_runtime_slot_char = Module['_ov25_runtime_slot_char'] = wasmExports['ov25_runtime_slot_char'].value;
  _ov25_screen = Module['_ov25_screen'] = wasmExports['ov25_screen'].value;
  _ov25_startup_flag = Module['_ov25_startup_flag'] = wasmExports['ov25_startup_flag'].value;
  _ov25_startup_pending = Module['_ov25_startup_pending'] = wasmExports['ov25_startup_pending'].value;
  _overboard_key = Module['_overboard_key'] = wasmExports['overboard_key'].value;
  _overflow_table = Module['_overflow_table'] = wasmExports['overflow_table'].value;
  _ovl01_active_nation_word = Module['_ovl01_active_nation_word'] = wasmExports['ovl01_active_nation_word'].value;
  _ovl01_alt_tap_armed = Module['_ovl01_alt_tap_armed'] = wasmExports['ovl01_alt_tap_armed'].value;
  _ovl01_audio_option_3 = Module['_ovl01_audio_option_3'] = wasmExports['ovl01_audio_option_3'].value;
  _ovl01_cheat_key_stage = Module['_ovl01_cheat_key_stage'] = wasmExports['ovl01_cheat_key_stage'].value;
  _ovl01_colony_options_hi = Module['_ovl01_colony_options_hi'] = wasmExports['ovl01_colony_options_hi'].value;
  _ovl01_colony_options_lo = Module['_ovl01_colony_options_lo'] = wasmExports['ovl01_colony_options_lo'].value;
  _ovl01_colony_options_word = Module['_ovl01_colony_options_word'] = wasmExports['ovl01_colony_options_word'].value;
  _ovl01_ctype_flags = Module['_ovl01_ctype_flags'] = wasmExports['ovl01_ctype_flags'].value;
  _ovl01_current_colony_plus4 = Module['_ovl01_current_colony_plus4'] = wasmExports['ovl01_current_colony_plus4'].value;
  _ovl01_current_village_index = Module['_ovl01_current_village_index'] = wasmExports['ovl01_current_village_index'].value;
  _ovl01_cursor_sprite_hi = Module['_ovl01_cursor_sprite_hi'] = wasmExports['ovl01_cursor_sprite_hi'].value;
  _ovl01_cursor_sprite_lo = Module['_ovl01_cursor_sprite_lo'] = wasmExports['ovl01_cursor_sprite_lo'].value;
  _ovl01_cursor_visible = Module['_ovl01_cursor_visible'] = wasmExports['ovl01_cursor_visible'].value;
  _ovl01_debug_ai_only_file = Module['_ovl01_debug_ai_only_file'] = wasmExports['ovl01_debug_ai_only_file'].value;
  _ovl01_debug_ai_only_section = Module['_ovl01_debug_ai_only_section'] = wasmExports['ovl01_debug_ai_only_section'].value;
  _ovl01_debug_europe_file = Module['_ovl01_debug_europe_file'] = wasmExports['ovl01_debug_europe_file'].value;
  _ovl01_debug_europe_section = Module['_ovl01_debug_europe_section'] = wasmExports['ovl01_debug_europe_section'].value;
  _ovl01_debug_human_file = Module['_ovl01_debug_human_file'] = wasmExports['ovl01_debug_human_file'].value;
  _ovl01_debug_human_section = Module['_ovl01_debug_human_section'] = wasmExports['ovl01_debug_human_section'].value;
  _ovl01_debug_indep_file = Module['_ovl01_debug_indep_file'] = wasmExports['ovl01_debug_indep_file'].value;
  _ovl01_debug_indep_section = Module['_ovl01_debug_indep_section'] = wasmExports['ovl01_debug_indep_section'].value;
  _ovl01_debug_marker_color = Module['_ovl01_debug_marker_color'] = wasmExports['ovl01_debug_marker_color'].value;
  _ovl01_debug_marker_value = Module['_ovl01_debug_marker_value'] = wasmExports['ovl01_debug_marker_value'].value;
  _ovl01_debug_marker_x = Module['_ovl01_debug_marker_x'] = wasmExports['ovl01_debug_marker_x'].value;
  _ovl01_debug_marker_y = Module['_ovl01_debug_marker_y'] = wasmExports['ovl01_debug_marker_y'].value;
  _ovl01_debug_memory_heap_hi = Module['_ovl01_debug_memory_heap_hi'] = wasmExports['ovl01_debug_memory_heap_hi'].value;
  _ovl01_debug_memory_heap_lo = Module['_ovl01_debug_memory_heap_lo'] = wasmExports['ovl01_debug_memory_heap_lo'].value;
  _ovl01_debug_memory_work_hi = Module['_ovl01_debug_memory_work_hi'] = wasmExports['ovl01_debug_memory_work_hi'].value;
  _ovl01_debug_memory_work_lo = Module['_ovl01_debug_memory_work_lo'] = wasmExports['ovl01_debug_memory_work_lo'].value;
  _ovl01_debug_option_mask = Module['_ovl01_debug_option_mask'] = wasmExports['ovl01_debug_option_mask'].value;
  _ovl01_debug_owner_file = Module['_ovl01_debug_owner_file'] = wasmExports['ovl01_debug_owner_file'].value;
  _ovl01_debug_owner_section = Module['_ovl01_debug_owner_section'] = wasmExports['ovl01_debug_owner_section'].value;
  _ovl01_debug_owner_war_file = Module['_ovl01_debug_owner_war_file'] = wasmExports['ovl01_debug_owner_war_file'].value;
  _ovl01_debug_owner_war_section = Module['_ovl01_debug_owner_war_section'] = wasmExports['ovl01_debug_owner_war_section'].value;
  _ovl01_debug_report_file = Module['_ovl01_debug_report_file'] = wasmExports['ovl01_debug_report_file'].value;
  _ovl01_debug_report_section = Module['_ovl01_debug_report_section'] = wasmExports['ovl01_debug_report_section'].value;
  _ovl01_debug_reveal_all = Module['_ovl01_debug_reveal_all'] = wasmExports['ovl01_debug_reveal_all'].value;
  _ovl01_debug_reveal_file = Module['_ovl01_debug_reveal_file'] = wasmExports['ovl01_debug_reveal_file'].value;
  _ovl01_debug_reveal_nation = Module['_ovl01_debug_reveal_nation'] = wasmExports['ovl01_debug_reveal_nation'].value;
  _ovl01_debug_reveal_section = Module['_ovl01_debug_reveal_section'] = wasmExports['ovl01_debug_reveal_section'].value;
  _ovl01_debug_ship_file = Module['_ovl01_debug_ship_file'] = wasmExports['ovl01_debug_ship_file'].value;
  _ovl01_debug_ship_section = Module['_ovl01_debug_ship_section'] = wasmExports['ovl01_debug_ship_section'].value;
  _ovl01_debug_sound_file = Module['_ovl01_debug_sound_file'] = wasmExports['ovl01_debug_sound_file'].value;
  _ovl01_debug_sound_id = Module['_ovl01_debug_sound_id'] = wasmExports['ovl01_debug_sound_id'].value;
  _ovl01_debug_sound_section = Module['_ovl01_debug_sound_section'] = wasmExports['ovl01_debug_sound_section'].value;
  _ovl01_debug_unit_file = Module['_ovl01_debug_unit_file'] = wasmExports['ovl01_debug_unit_file'].value;
  _ovl01_debug_unit_section = Module['_ovl01_debug_unit_section'] = wasmExports['ovl01_debug_unit_section'].value;
  _ovl01_debug_unit_war_file = Module['_ovl01_debug_unit_war_file'] = wasmExports['ovl01_debug_unit_war_file'].value;
  _ovl01_debug_unit_war_section = Module['_ovl01_debug_unit_war_section'] = wasmExports['ovl01_debug_unit_war_section'].value;
  _ovl01_dialog_input_buf = Module['_ovl01_dialog_input_buf'] = wasmExports['ovl01_dialog_input_buf'].value;
  _ovl01_dialog_theme_ptr_hi = Module['_ovl01_dialog_theme_ptr_hi'] = wasmExports['ovl01_dialog_theme_ptr_hi'].value;
  _ovl01_dialog_theme_ptr_lo = Module['_ovl01_dialog_theme_ptr_lo'] = wasmExports['ovl01_dialog_theme_ptr_lo'].value;
  _ovl01_dialog_tribe_context = Module['_ovl01_dialog_tribe_context'] = wasmExports['ovl01_dialog_tribe_context'].value;
  _ovl01_drag_move_active = Module['_ovl01_drag_move_active'] = wasmExports['ovl01_drag_move_active'].value;
  _ovl01_end_of_turn_flag = Module['_ovl01_end_of_turn_flag'] = wasmExports['ovl01_end_of_turn_flag'].value;
  _ovl01_had_active_unit_this_turn = Module['_ovl01_had_active_unit_this_turn'] = wasmExports['ovl01_had_active_unit_this_turn'].value;
  _ovl01_heap_mark_27b2 = Module['_ovl01_heap_mark_27b2'] = wasmExports['ovl01_heap_mark_27b2'].value;
  _ovl01_key_europe_war_block = Module['_ovl01_key_europe_war_block'] = wasmExports['ovl01_key_europe_war_block'].value;
  _ovl01_key_handled = Module['_ovl01_key_handled'] = wasmExports['ovl01_key_handled'].value;
  _ovl01_key_landho = Module['_ovl01_key_landho'] = wasmExports['ovl01_key_landho'].value;
  _ovl01_key_pick_route = Module['_ovl01_key_pick_route'] = wasmExports['ovl01_key_pick_route'].value;
  _ovl01_key_quit_confirm = Module['_ovl01_key_quit_confirm'] = wasmExports['ovl01_key_quit_confirm'].value;
  _ovl01_key_retire_confirm = Module['_ovl01_key_retire_confirm'] = wasmExports['ovl01_key_retire_confirm'].value;
  _ovl01_last_key = Module['_ovl01_last_key'] = wasmExports['ovl01_last_key'].value;
  _ovl01_map_pixel_height = Module['_ovl01_map_pixel_height'] = wasmExports['ovl01_map_pixel_height'].value;
  _ovl01_map_pixel_width = Module['_ovl01_map_pixel_width'] = wasmExports['ovl01_map_pixel_width'].value;
  _ovl01_minimap_origin_x = Module['_ovl01_minimap_origin_x'] = wasmExports['ovl01_minimap_origin_x'].value;
  _ovl01_minimap_origin_y = Module['_ovl01_minimap_origin_y'] = wasmExports['ovl01_minimap_origin_y'].value;
  _ovl01_mouse_hover_region = Module['_ovl01_mouse_hover_region'] = wasmExports['ovl01_mouse_hover_region'].value;
  _ovl01_mouse_press_region = Module['_ovl01_mouse_press_region'] = wasmExports['ovl01_mouse_press_region'].value;
  _ovl01_mouse_press_tick = Module['_ovl01_mouse_press_tick'] = wasmExports['ovl01_mouse_press_tick'].value;
  _ovl01_nation_region_table = Module['_ovl01_nation_region_table'] = wasmExports['ovl01_nation_region_table'].value;
  _ovl01_options_hi = Module['_ovl01_options_hi'] = wasmExports['ovl01_options_hi'].value;
  _ovl01_options_lo = Module['_ovl01_options_lo'] = wasmExports['ovl01_options_lo'].value;
  _ovl01_palette_cycling_disabled = Module['_ovl01_palette_cycling_disabled'] = wasmExports['ovl01_palette_cycling_disabled'].value;
  _ovl01_quit_to_title_flag = Module['_ovl01_quit_to_title_flag'] = wasmExports['ovl01_quit_to_title_flag'].value;
  _ovl01_rebel_percent_word = Module['_ovl01_rebel_percent_word'] = wasmExports['ovl01_rebel_percent_word'].value;
  _ovl01_region_flags = Module['_ovl01_region_flags'] = wasmExports['ovl01_region_flags'].value;
  _ovl01_region_tile_counts = Module['_ovl01_region_tile_counts'] = wasmExports['ovl01_region_tile_counts'].value;
  _ovl01_scroll_page_step = Module['_ovl01_scroll_page_step'] = wasmExports['ovl01_scroll_page_step'].value;
  _ovl01_scroll_x_tile = Module['_ovl01_scroll_x_tile'] = wasmExports['ovl01_scroll_x_tile'].value;
  _ovl01_scroll_y_tile = Module['_ovl01_scroll_y_tile'] = wasmExports['ovl01_scroll_y_tile'].value;
  _ovl01_str_close_paren = Module['_ovl01_str_close_paren'] = wasmExports['ovl01_str_close_paren'].value;
  _ovl01_str_id_cancel = Module['_ovl01_str_id_cancel'] = wasmExports['ovl01_str_id_cancel'].value;
  _ovl01_str_id_free_colonist = Module['_ovl01_str_id_free_colonist'] = wasmExports['ovl01_str_id_free_colonist'].value;
  _ovl01_str_id_specialist = Module['_ovl01_str_id_specialist'] = wasmExports['ovl01_str_id_specialist'].value;
  _ovl01_str_open_paren = Module['_ovl01_str_open_paren'] = wasmExports['ovl01_str_open_paren'].value;
  _ovl01_tile_shift = Module['_ovl01_tile_shift'] = wasmExports['ovl01_tile_shift'].value;
  _ovl01_tutorial_flags_0 = Module['_ovl01_tutorial_flags_0'] = wasmExports['ovl01_tutorial_flags_0'].value;
  _ovl01_tutorial_flags_1 = Module['_ovl01_tutorial_flags_1'] = wasmExports['ovl01_tutorial_flags_1'].value;
  _ovl01_tutorial_flags_6 = Module['_ovl01_tutorial_flags_6'] = wasmExports['ovl01_tutorial_flags_6'].value;
  _ovl01_tutorial_flags_7 = Module['_ovl01_tutorial_flags_7'] = wasmExports['ovl01_tutorial_flags_7'].value;
  _ovl01_unit_count = Module['_ovl01_unit_count'] = wasmExports['ovl01_unit_count'].value;
  _ovl01_unit_flash_enabled = Module['_ovl01_unit_flash_enabled'] = wasmExports['ovl01_unit_flash_enabled'].value;
  _ovl01_unit_sprite_sheet_hi = Module['_ovl01_unit_sprite_sheet_hi'] = wasmExports['ovl01_unit_sprite_sheet_hi'].value;
  _ovl01_unit_sprite_sheet_lo = Module['_ovl01_unit_sprite_sheet_lo'] = wasmExports['ovl01_unit_sprite_sheet_lo'].value;
  _ovl01_view_nation_word = Module['_ovl01_view_nation_word'] = wasmExports['ovl01_view_nation_word'].value;
  _ovl01_viewport_origin_x = Module['_ovl01_viewport_origin_x'] = wasmExports['ovl01_viewport_origin_x'].value;
  _ovl01_viewport_origin_y = Module['_ovl01_viewport_origin_y'] = wasmExports['ovl01_viewport_origin_y'].value;
  _ovl01_zoom_level = Module['_ovl01_zoom_level'] = wasmExports['ovl01_zoom_level'].value;
  _ovl02_action_treasury_bytes = Module['_ovl02_action_treasury_bytes'] = wasmExports['ovl02_action_treasury_bytes'].value;
  _ovl02_build_refresh = Module['_ovl02_build_refresh'] = wasmExports['ovl02_build_refresh'].value;
  _ovl02_byte_0337 = Module['_ovl02_byte_0337'] = wasmExports['ovl02_byte_0337'].value;
  _ovl02_byte_0339 = Module['_ovl02_byte_0339'] = wasmExports['ovl02_byte_0339'].value;
  _ovl02_byte_5384 = Module['_ovl02_byte_5384'] = wasmExports['ovl02_byte_5384'].value;
  _ovl02_colony_option = Module['_ovl02_colony_option'] = wasmExports['ovl02_colony_option'].value;
  _ovl02_colony_rank_table_9870 = Module['_ovl02_colony_rank_table_9870'] = wasmExports['ovl02_colony_rank_table_9870'].value;
  _ovl02_comma_0ba7 = Module['_ovl02_comma_0ba7'] = wasmExports['ovl02_comma_0ba7'].value;
  _ovl02_comma_0ba9 = Module['_ovl02_comma_0ba9'] = wasmExports['ovl02_comma_0ba9'].value;
  _ovl02_comma_0bab = Module['_ovl02_comma_0bab'] = wasmExports['ovl02_comma_0bab'].value;
  _ovl02_cra_name_res_2dc0 = Module['_ovl02_cra_name_res_2dc0'] = wasmExports['ovl02_cra_name_res_2dc0'].value;
  _ovl02_cra_prof_names_8ea2 = Module['_ovl02_cra_prof_names_8ea2'] = wasmExports['ovl02_cra_prof_names_8ea2'].value;
  _ovl02_cra_village_8d4c = Module['_ovl02_cra_village_8d4c'] = wasmExports['ovl02_cra_village_8d4c'].value;
  _ovl02_data_0c8d = Module['_ovl02_data_0c8d'] = wasmExports['ovl02_data_0c8d'].value;
  _ovl02_data_0c99 = Module['_ovl02_data_0c99'] = wasmExports['ovl02_data_0c99'].value;
  _ovl02_data_0cd6 = Module['_ovl02_data_0cd6'] = wasmExports['ovl02_data_0cd6'].value;
  _ovl02_data_0d3d = Module['_ovl02_data_0d3d'] = wasmExports['ovl02_data_0d3d'].value;
  _ovl02_data_0d47 = Module['_ovl02_data_0d47'] = wasmExports['ovl02_data_0d47'].value;
  _ovl02_data_9820 = Module['_ovl02_data_9820'] = wasmExports['ovl02_data_9820'].value;
  _ovl02_dialog_key_tutorial16 = Module['_ovl02_dialog_key_tutorial16'] = wasmExports['ovl02_dialog_key_tutorial16'].value;
  _ovl02_dialog_str_1_9d12 = Module['_ovl02_dialog_str_1_9d12'] = wasmExports['ovl02_dialog_str_1_9d12'].value;
  _ovl02_ds_0070_word = Module['_ovl02_ds_0070_word'] = wasmExports['ovl02_ds_0070_word'].value;
  _ovl02_ds_0174_word = Module['_ovl02_ds_0174_word'] = wasmExports['ovl02_ds_0174_word'].value;
  _ovl02_ds_0176_word = Module['_ovl02_ds_0176_word'] = wasmExports['ovl02_ds_0176_word'].value;
  _ovl02_ds_017c_word = Module['_ovl02_ds_017c_word'] = wasmExports['ovl02_ds_017c_word'].value;
  _ovl02_ds_017e_word = Module['_ovl02_ds_017e_word'] = wasmExports['ovl02_ds_017e_word'].value;
  _ovl02_ds_024b_byte = Module['_ovl02_ds_024b_byte'] = wasmExports['ovl02_ds_024b_byte'].value;
  _ovl02_ds_032e_word = Module['_ovl02_ds_032e_word'] = wasmExports['ovl02_ds_032e_word'].value;
  _ovl02_ds_0330_word = Module['_ovl02_ds_0330_word'] = wasmExports['ovl02_ds_0330_word'].value;
  _ovl02_ds_0332_word = Module['_ovl02_ds_0332_word'] = wasmExports['ovl02_ds_0332_word'].value;
  _ovl02_ds_0334_word = Module['_ovl02_ds_0334_word'] = wasmExports['ovl02_ds_0334_word'].value;
  _ovl02_ds_0338_byte = Module['_ovl02_ds_0338_byte'] = wasmExports['ovl02_ds_0338_byte'].value;
  _ovl02_ds_033a_byte = Module['_ovl02_ds_033a_byte'] = wasmExports['ovl02_ds_033a_byte'].value;
  _ovl02_ds_0342_word = Module['_ovl02_ds_0342_word'] = wasmExports['ovl02_ds_0342_word'].value;
  _ovl02_ds_0344_word = Module['_ovl02_ds_0344_word'] = wasmExports['ovl02_ds_0344_word'].value;
  _ovl02_ds_0348_word = Module['_ovl02_ds_0348_word'] = wasmExports['ovl02_ds_0348_word'].value;
  _ovl02_ds_034a_word = Module['_ovl02_ds_034a_word'] = wasmExports['ovl02_ds_034a_word'].value;
  _ovl02_ds_034e_word = Module['_ovl02_ds_034e_word'] = wasmExports['ovl02_ds_034e_word'].value;
  _ovl02_ds_035c_word = Module['_ovl02_ds_035c_word'] = wasmExports['ovl02_ds_035c_word'].value;
  _ovl02_ds_0828_byte = Module['_ovl02_ds_0828_byte'] = wasmExports['ovl02_ds_0828_byte'].value;
  _ovl02_ds_0835_byte = Module['_ovl02_ds_0835_byte'] = wasmExports['ovl02_ds_0835_byte'].value;
  _ovl02_ds_083e_word = Module['_ovl02_ds_083e_word'] = wasmExports['ovl02_ds_083e_word'].value;
  _ovl02_ds_0840_word = Module['_ovl02_ds_0840_word'] = wasmExports['ovl02_ds_0840_word'].value;
  _ovl02_ds_0842_word = Module['_ovl02_ds_0842_word'] = wasmExports['ovl02_ds_0842_word'].value;
  _ovl02_ds_0844_word = Module['_ovl02_ds_0844_word'] = wasmExports['ovl02_ds_0844_word'].value;
  _ovl02_ds_0890_word = Module['_ovl02_ds_0890_word'] = wasmExports['ovl02_ds_0890_word'].value;
  _ovl02_ds_089e_word = Module['_ovl02_ds_089e_word'] = wasmExports['ovl02_ds_089e_word'].value;
  _ovl02_ds_08a0_word = Module['_ovl02_ds_08a0_word'] = wasmExports['ovl02_ds_08a0_word'].value;
  _ovl02_ds_0b98_word = Module['_ovl02_ds_0b98_word'] = wasmExports['ovl02_ds_0b98_word'].value;
  _ovl02_ds_0b9a_byte = Module['_ovl02_ds_0b9a_byte'] = wasmExports['ovl02_ds_0b9a_byte'].value;
  _ovl02_ds_0b9b_byte = Module['_ovl02_ds_0b9b_byte'] = wasmExports['ovl02_ds_0b9b_byte'].value;
  _ovl02_ds_0b9c_byte = Module['_ovl02_ds_0b9c_byte'] = wasmExports['ovl02_ds_0b9c_byte'].value;
  _ovl02_ds_0b9d_byte = Module['_ovl02_ds_0b9d_byte'] = wasmExports['ovl02_ds_0b9d_byte'].value;
  _ovl02_ds_0b9e_byte = Module['_ovl02_ds_0b9e_byte'] = wasmExports['ovl02_ds_0b9e_byte'].value;
  _ovl02_ds_0b9f_byte = Module['_ovl02_ds_0b9f_byte'] = wasmExports['ovl02_ds_0b9f_byte'].value;
  _ovl02_ds_0d04_word = Module['_ovl02_ds_0d04_word'] = wasmExports['ovl02_ds_0d04_word'].value;
  _ovl02_ds_1f5c_word = Module['_ovl02_ds_1f5c_word'] = wasmExports['ovl02_ds_1f5c_word'].value;
  _ovl02_ds_1f66_word = Module['_ovl02_ds_1f66_word'] = wasmExports['ovl02_ds_1f66_word'].value;
  _ovl02_ds_1f68_word = Module['_ovl02_ds_1f68_word'] = wasmExports['ovl02_ds_1f68_word'].value;
  _ovl02_ds_5380_byte = Module['_ovl02_ds_5380_byte'] = wasmExports['ovl02_ds_5380_byte'].value;
  _ovl02_ds_5382_byte = Module['_ovl02_ds_5382_byte'] = wasmExports['ovl02_ds_5382_byte'].value;
  _ovl02_ds_5383_byte = Module['_ovl02_ds_5383_byte'] = wasmExports['ovl02_ds_5383_byte'].value;
  _ovl02_ds_5386_byte = Module['_ovl02_ds_5386_byte'] = wasmExports['ovl02_ds_5386_byte'].value;
  _ovl02_ds_5387_byte = Module['_ovl02_ds_5387_byte'] = wasmExports['ovl02_ds_5387_byte'].value;
  _ovl02_ds_53c2_word = Module['_ovl02_ds_53c2_word'] = wasmExports['ovl02_ds_53c2_word'].value;
  _ovl02_ds_8d56_word = Module['_ovl02_ds_8d56_word'] = wasmExports['ovl02_ds_8d56_word'].value;
  _ovl02_ds_8d58_word = Module['_ovl02_ds_8d58_word'] = wasmExports['ovl02_ds_8d58_word'].value;
  _ovl02_ds_8d5e_word = Module['_ovl02_ds_8d5e_word'] = wasmExports['ovl02_ds_8d5e_word'].value;
  _ovl02_ds_8d60_word = Module['_ovl02_ds_8d60_word'] = wasmExports['ovl02_ds_8d60_word'].value;
  _ovl02_ds_8d7c_byte = Module['_ovl02_ds_8d7c_byte'] = wasmExports['ovl02_ds_8d7c_byte'].value;
  _ovl02_ds_8d7e_byte = Module['_ovl02_ds_8d7e_byte'] = wasmExports['ovl02_ds_8d7e_byte'].value;
  _ovl02_ds_8d7e_word = Module['_ovl02_ds_8d7e_word'] = wasmExports['ovl02_ds_8d7e_word'].value;
  _ovl02_ds_9cb0_word = Module['_ovl02_ds_9cb0_word'] = wasmExports['ovl02_ds_9cb0_word'].value;
  _ovl02_ds_9cb2_word = Module['_ovl02_ds_9cb2_word'] = wasmExports['ovl02_ds_9cb2_word'].value;
  _ovl02_ds_9cb4_word = Module['_ovl02_ds_9cb4_word'] = wasmExports['ovl02_ds_9cb4_word'].value;
  _ovl02_ds_9cb6_word = Module['_ovl02_ds_9cb6_word'] = wasmExports['ovl02_ds_9cb6_word'].value;
  _ovl02_ds_9cc8_word = Module['_ovl02_ds_9cc8_word'] = wasmExports['ovl02_ds_9cc8_word'].value;
  _ovl02_ds_a88a_byte = Module['_ovl02_ds_a88a_byte'] = wasmExports['ovl02_ds_a88a_byte'].value;
  _ovl02_ds_a88b_byte = Module['_ovl02_ds_a88b_byte'] = wasmExports['ovl02_ds_a88b_byte'].value;
  _ovl02_ds_a88c_byte = Module['_ovl02_ds_a88c_byte'] = wasmExports['ovl02_ds_a88c_byte'].value;
  _ovl02_ds_a88d_byte = Module['_ovl02_ds_a88d_byte'] = wasmExports['ovl02_ds_a88d_byte'].value;
  _ovl02_ds_a88e_byte = Module['_ovl02_ds_a88e_byte'] = wasmExports['ovl02_ds_a88e_byte'].value;
  _ovl02_ds_a88f_byte = Module['_ovl02_ds_a88f_byte'] = wasmExports['ovl02_ds_a88f_byte'].value;
  _ovl02_ds_a890_byte = Module['_ovl02_ds_a890_byte'] = wasmExports['ovl02_ds_a890_byte'].value;
  _ovl02_message_choice = Module['_ovl02_message_choice'] = wasmExports['ovl02_message_choice'].value;
  _ovl02_message_context_a = Module['_ovl02_message_context_a'] = wasmExports['ovl02_message_context_a'].value;
  _ovl02_message_context_b = Module['_ovl02_message_context_b'] = wasmExports['ovl02_message_context_b'].value;
  _ovl02_message_context_pending = Module['_ovl02_message_context_pending'] = wasmExports['ovl02_message_context_pending'].value;
  _ovl02_nation_field_5a_8862 = Module['_ovl02_nation_field_5a_8862'] = wasmExports['ovl02_nation_field_5a_8862'].value;
  _ovl02_nation_tax_8809 = Module['_ovl02_nation_tax_8809'] = wasmExports['ovl02_nation_tax_8809'].value;
  _ovl02_notice_text_ids = Module['_ovl02_notice_text_ids'] = wasmExports['ovl02_notice_text_ids'].value;
  _ovl02_panel_mode = Module['_ovl02_panel_mode'] = wasmExports['ovl02_panel_mode'].value;
  _ovl02_player_control_543f = Module['_ovl02_player_control_543f'] = wasmExports['ovl02_player_control_543f'].value;
  _ovl02_profession_fmt_8ea4 = Module['_ovl02_profession_fmt_8ea4'] = wasmExports['ovl02_profession_fmt_8ea4'].value;
  _ovl02_profession_name_8ea2 = Module['_ovl02_profession_name_8ea2'] = wasmExports['ovl02_profession_name_8ea2'].value;
  _ovl02_purchase_item_name_9cd2 = Module['_ovl02_purchase_item_name_9cd2'] = wasmExports['ovl02_purchase_item_name_9cd2'].value;
  _ovl02_season_text_ids = Module['_ovl02_season_text_ids'] = wasmExports['ovl02_season_text_ids'].value;
  _ovl02_selected_colony_offset = Module['_ovl02_selected_colony_offset'] = wasmExports['ovl02_selected_colony_offset'].value;
  _ovl02_sprite_table_0260 = Module['_ovl02_sprite_table_0260'] = wasmExports['ovl02_sprite_table_0260'].value;
  _ovl02_str_0bba = Module['_ovl02_str_0bba'] = wasmExports['ovl02_str_0bba'].value;
  _ovl02_str_0bc7 = Module['_ovl02_str_0bc7'] = wasmExports['ovl02_str_0bc7'].value;
  _ovl02_str_0bd5 = Module['_ovl02_str_0bd5'] = wasmExports['ovl02_str_0bd5'].value;
  _ovl02_str_0bdf = Module['_ovl02_str_0bdf'] = wasmExports['ovl02_str_0bdf'].value;
  _ovl02_str_0be9 = Module['_ovl02_str_0be9'] = wasmExports['ovl02_str_0be9'].value;
  _ovl02_str_0bee = Module['_ovl02_str_0bee'] = wasmExports['ovl02_str_0bee'].value;
  _ovl02_str_0bf6 = Module['_ovl02_str_0bf6'] = wasmExports['ovl02_str_0bf6'].value;
  _ovl02_str_0bf8 = Module['_ovl02_str_0bf8'] = wasmExports['ovl02_str_0bf8'].value;
  _ovl02_str_0c01 = Module['_ovl02_str_0c01'] = wasmExports['ovl02_str_0c01'].value;
  _ovl02_str_0c09 = Module['_ovl02_str_0c09'] = wasmExports['ovl02_str_0c09'].value;
  _ovl02_str_0c11 = Module['_ovl02_str_0c11'] = wasmExports['ovl02_str_0c11'].value;
  _ovl02_str_0c1a = Module['_ovl02_str_0c1a'] = wasmExports['ovl02_str_0c1a'].value;
  _ovl02_str_0c20 = Module['_ovl02_str_0c20'] = wasmExports['ovl02_str_0c20'].value;
  _ovl02_str_0c29 = Module['_ovl02_str_0c29'] = wasmExports['ovl02_str_0c29'].value;
  _ovl02_str_0c31 = Module['_ovl02_str_0c31'] = wasmExports['ovl02_str_0c31'].value;
  _ovl02_str_0c3b = Module['_ovl02_str_0c3b'] = wasmExports['ovl02_str_0c3b'].value;
  _ovl02_str_0c47 = Module['_ovl02_str_0c47'] = wasmExports['ovl02_str_0c47'].value;
  _ovl02_str_0c56 = Module['_ovl02_str_0c56'] = wasmExports['ovl02_str_0c56'].value;
  _ovl02_str_0c5f = Module['_ovl02_str_0c5f'] = wasmExports['ovl02_str_0c5f'].value;
  _ovl02_str_0c68 = Module['_ovl02_str_0c68'] = wasmExports['ovl02_str_0c68'].value;
  _ovl02_str_0c74 = Module['_ovl02_str_0c74'] = wasmExports['ovl02_str_0c74'].value;
  _ovl02_str_0c7c = Module['_ovl02_str_0c7c'] = wasmExports['ovl02_str_0c7c'].value;
  _ovl02_str_0cc0 = Module['_ovl02_str_0cc0'] = wasmExports['ovl02_str_0cc0'].value;
  _ovl02_str_0cc2 = Module['_ovl02_str_0cc2'] = wasmExports['ovl02_str_0cc2'].value;
  _ovl02_str_buyme0_0d29 = Module['_ovl02_str_buyme0_0d29'] = wasmExports['ovl02_str_buyme0_0d29'].value;
  _ovl02_str_buyme1_0d22 = Module['_ovl02_str_buyme1_0d22'] = wasmExports['ovl02_str_buyme1_0d22'].value;
  _ovl02_str_colonyunit_0ced = Module['_ovl02_str_colonyunit_0ced'] = wasmExports['ovl02_str_colonyunit_0ced'].value;
  _ovl02_str_colonyunit_0d06 = Module['_ovl02_str_colonyunit_0d06'] = wasmExports['ovl02_str_colonyunit_0d06'].value;
  _ovl02_str_custom_0cb9 = Module['_ovl02_str_custom_0cb9'] = wasmExports['ovl02_str_custom_0cb9'].value;
  _ovl02_str_game_087c = Module['_ovl02_str_game_087c'] = wasmExports['ovl02_str_game_087c'].value;
  _ovl02_str_howmuch1_0cc4 = Module['_ovl02_str_howmuch1_0cc4'] = wasmExports['ovl02_str_howmuch1_0cc4'].value;
  _ovl02_str_howmuch2_0ccd = Module['_ovl02_str_howmuch2_0ccd'] = wasmExports['ovl02_str_howmuch2_0ccd'].value;
  _ovl02_str_howmuch3_0ce4 = Module['_ovl02_str_howmuch3_0ce4'] = wasmExports['ovl02_str_howmuch3_0ce4'].value;
  _ovl02_str_indianland_0c82 = Module['_ovl02_str_indianland_0c82'] = wasmExports['ovl02_str_indianland_0c82'].value;
  _ovl02_str_lobotomize_0cae = Module['_ovl02_str_lobotomize_0cae'] = wasmExports['ovl02_str_lobotomize_0cae'].value;
  _ovl02_str_pipe_0ca3 = Module['_ovl02_str_pipe_0ca3'] = wasmExports['ovl02_str_pipe_0ca3'].value;
  _ovl02_str_plus_0ca8 = Module['_ovl02_str_plus_0ca8'] = wasmExports['ovl02_str_plus_0ca8'].value;
  _ovl02_str_renamecolony_0d30 = Module['_ovl02_str_renamecolony_0d30'] = wasmExports['ovl02_str_renamecolony_0d30'].value;
  _ovl02_str_separator_0d1d = Module['_ovl02_str_separator_0d1d'] = wasmExports['ovl02_str_separator_0d1d'].value;
  _ovl02_str_shipoptions_0cf8 = Module['_ovl02_str_shipoptions_0cf8'] = wasmExports['ovl02_str_shipoptions_0cf8'].value;
  _ovl02_str_slash_0cac = Module['_ovl02_str_slash_0cac'] = wasmExports['ovl02_str_slash_0cac'].value;
  _ovl02_str_unitoptions_0d11 = Module['_ovl02_str_unitoptions_0d11'] = wasmExports['ovl02_str_unitoptions_0d11'].value;
  _ovl02_table_0224 = Module['_ovl02_table_0224'] = wasmExports['ovl02_table_0224'].value;
  _ovl02_table_022a = Module['_ovl02_table_022a'] = wasmExports['ovl02_table_022a'].value;
  _ovl02_table_0230 = Module['_ovl02_table_0230'] = wasmExports['ovl02_table_0230'].value;
  _ovl02_table_0236 = Module['_ovl02_table_0236'] = wasmExports['ovl02_table_0236'].value;
  _ovl02_table_023c = Module['_ovl02_table_023c'] = wasmExports['ovl02_table_023c'].value;
  _ovl02_table_0242 = Module['_ovl02_table_0242'] = wasmExports['ovl02_table_0242'].value;
  _ovl02_table_0248 = Module['_ovl02_table_0248'] = wasmExports['ovl02_table_0248'].value;
  _ovl02_table_8d62 = Module['_ovl02_table_8d62'] = wasmExports['ovl02_table_8d62'].value;
  _ovl02_table_8dc8 = Module['_ovl02_table_8dc8'] = wasmExports['ovl02_table_8dc8'].value;
  _ovl02_table_8e32 = Module['_ovl02_table_8e32'] = wasmExports['ovl02_table_8e32'].value;
  _ovl02_table_8e5a = Module['_ovl02_table_8e5a'] = wasmExports['ovl02_table_8e5a'].value;
  _ovl02_table_8ea6 = Module['_ovl02_table_8ea6'] = wasmExports['ovl02_table_8ea6'].value;
  _ovl02_table_8f82 = Module['_ovl02_table_8f82'] = wasmExports['ovl02_table_8f82'].value;
  _ovl02_table_8f87 = Module['_ovl02_table_8f87'] = wasmExports['ovl02_table_8f87'].value;
  _ovl02_table_8f88 = Module['_ovl02_table_8f88'] = wasmExports['ovl02_table_8f88'].value;
  _ovl02_terrain_owner_2f7b = Module['_ovl02_terrain_owner_2f7b'] = wasmExports['ovl02_terrain_owner_2f7b'].value;
  _ovl02_tile_grid_8d9e = Module['_ovl02_tile_grid_8d9e'] = wasmExports['ovl02_tile_grid_8d9e'].value;
  _ovl02_tile_grid_8df0 = Module['_ovl02_tile_grid_8df0'] = wasmExports['ovl02_tile_grid_8df0'].value;
  _ovl02_timer_8d5a = Module['_ovl02_timer_8d5a'] = wasmExports['ovl02_timer_8d5a'].value;
  _ovl02_timer_8d5e = Module['_ovl02_timer_8d5e'] = wasmExports['ovl02_timer_8d5e'].value;
  _ovl02_unit_order_314c = Module['_ovl02_unit_order_314c'] = wasmExports['ovl02_unit_order_314c'].value;
  _ovl02_unit_owner_flags_3147 = Module['_ovl02_unit_owner_flags_3147'] = wasmExports['ovl02_unit_owner_flags_3147'].value;
  _ovl02_unit_tools_3159 = Module['_ovl02_unit_tools_3159'] = wasmExports['ovl02_unit_tools_3159'].value;
  _ovl02_unit_type_names = Module['_ovl02_unit_type_names'] = wasmExports['ovl02_unit_type_names'].value;
  _ovl02_unit_type_text_ids = Module['_ovl02_unit_type_text_ids'] = wasmExports['ovl02_unit_type_text_ids'].value;
  _ovl02_warehouse_type_names = Module['_ovl02_warehouse_type_names'] = wasmExports['ovl02_warehouse_type_names'].value;
  _ovl02_word_033e = Module['_ovl02_word_033e'] = wasmExports['ovl02_word_033e'].value;
  _ovl02_word_083a = Module['_ovl02_word_083a'] = wasmExports['ovl02_word_083a'].value;
  _ovl02_word_083c = Module['_ovl02_word_083c'] = wasmExports['ovl02_word_083c'].value;
  _ovl02_word_089e = Module['_ovl02_word_089e'] = wasmExports['ovl02_word_089e'].value;
  _ovl02_word_08a0 = Module['_ovl02_word_08a0'] = wasmExports['ovl02_word_08a0'].value;
  _ovl02_word_2da8 = Module['_ovl02_word_2da8'] = wasmExports['ovl02_word_2da8'].value;
  _ovl02_word_2daa = Module['_ovl02_word_2daa'] = wasmExports['ovl02_word_2daa'].value;
  _ovl02_word_2dac = Module['_ovl02_word_2dac'] = wasmExports['ovl02_word_2dac'].value;
  _ovl02_word_2dae = Module['_ovl02_word_2dae'] = wasmExports['ovl02_word_2dae'].value;
  _ovl02_word_2db4 = Module['_ovl02_word_2db4'] = wasmExports['ovl02_word_2db4'].value;
  _ovl02_word_2db6 = Module['_ovl02_word_2db6'] = wasmExports['ovl02_word_2db6'].value;
  _ovl02_word_2dd0 = Module['_ovl02_word_2dd0'] = wasmExports['ovl02_word_2dd0'].value;
  _ovl02_word_2de8 = Module['_ovl02_word_2de8'] = wasmExports['ovl02_word_2de8'].value;
  _ovl02_word_2df8 = Module['_ovl02_word_2df8'] = wasmExports['ovl02_word_2df8'].value;
  _ovl02_word_2e0a = Module['_ovl02_word_2e0a'] = wasmExports['ovl02_word_2e0a'].value;
  _ovl02_word_2e10 = Module['_ovl02_word_2e10'] = wasmExports['ovl02_word_2e10'].value;
  _ovl02_word_2e12 = Module['_ovl02_word_2e12'] = wasmExports['ovl02_word_2e12'].value;
  _ovl02_word_2e2e = Module['_ovl02_word_2e2e'] = wasmExports['ovl02_word_2e2e'].value;
  _ovl02_word_2e38 = Module['_ovl02_word_2e38'] = wasmExports['ovl02_word_2e38'].value;
  _ovl02_word_2e60 = Module['_ovl02_word_2e60'] = wasmExports['ovl02_word_2e60'].value;
  _ovl02_word_2eae = Module['_ovl02_word_2eae'] = wasmExports['ovl02_word_2eae'].value;
  _ovl02_word_2eb0 = Module['_ovl02_word_2eb0'] = wasmExports['ovl02_word_2eb0'].value;
  _ovl02_word_2eb8 = Module['_ovl02_word_2eb8'] = wasmExports['ovl02_word_2eb8'].value;
  _ovl02_word_2f5e = Module['_ovl02_word_2f5e'] = wasmExports['ovl02_word_2f5e'].value;
  _ovl02_word_839e = Module['_ovl02_word_839e'] = wasmExports['ovl02_word_839e'].value;
  _ovl02_word_83a0 = Module['_ovl02_word_83a0'] = wasmExports['ovl02_word_83a0'].value;
  _ovl02_word_83a2 = Module['_ovl02_word_83a2'] = wasmExports['ovl02_word_83a2'].value;
  _ovl02_word_83a4 = Module['_ovl02_word_83a4'] = wasmExports['ovl02_word_83a4'].value;
  _ovl02_word_939a = Module['_ovl02_word_939a'] = wasmExports['ovl02_word_939a'].value;
  _ovl02_word_93a0 = Module['_ovl02_word_93a0'] = wasmExports['ovl02_word_93a0'].value;
  _ovl02_word_93a2 = Module['_ovl02_word_93a2'] = wasmExports['ovl02_word_93a2'].value;
  _ovl02_word_93a4 = Module['_ovl02_word_93a4'] = wasmExports['ovl02_word_93a4'].value;
  _ovl02_word_93a6 = Module['_ovl02_word_93a6'] = wasmExports['ovl02_word_93a6'].value;
  _ovl02_word_93a8 = Module['_ovl02_word_93a8'] = wasmExports['ovl02_word_93a8'].value;
  _ovl02_word_93aa = Module['_ovl02_word_93aa'] = wasmExports['ovl02_word_93aa'].value;
  _ovl02_word_93ae = Module['_ovl02_word_93ae'] = wasmExports['ovl02_word_93ae'].value;
  _ovl02_word_97dc = Module['_ovl02_word_97dc'] = wasmExports['ovl02_word_97dc'].value;
  _ovl02_word_97e0 = Module['_ovl02_word_97e0'] = wasmExports['ovl02_word_97e0'].value;
  _ovl02_wt_table_5236 = Module['_ovl02_wt_table_5236'] = wasmExports['ovl02_wt_table_5236'].value;
  _ovl03_endgame_active = Module['_ovl03_endgame_active'] = wasmExports['ovl03_endgame_active'].value;
  _ovl03_independence_pending = Module['_ovl03_independence_pending'] = wasmExports['ovl03_independence_pending'].value;
  _ovl05_bar_color_bg = Module['_ovl05_bar_color_bg'] = wasmExports['ovl05_bar_color_bg'].value;
  _ovl05_cargo_name_ids = Module['_ovl05_cargo_name_ids'] = wasmExports['ovl05_cargo_name_ids'].value;
  _ovl05_colony_bells_production = Module['_ovl05_colony_bells_production'] = wasmExports['ovl05_colony_bells_production'].value;
  _ovl05_congress_nation = Module['_ovl05_congress_nation'] = wasmExports['ovl05_congress_nation'].value;
  _ovl05_congress_skip_flag = Module['_ovl05_congress_skip_flag'] = wasmExports['ovl05_congress_skip_flag'].value;
  _ovl05_continental_forces = Module['_ovl05_continental_forces'] = wasmExports['ovl05_continental_forces'].value;
  _ovl05_currency_suffix = Module['_ovl05_currency_suffix'] = wasmExports['ovl05_currency_suffix'].value;
  _ovl05_debug_reveal = Module['_ovl05_debug_reveal'] = wasmExports['ovl05_debug_reveal'].value;
  _ovl05_difficulty_name_ids = Module['_ovl05_difficulty_name_ids'] = wasmExports['ovl05_difficulty_name_ids'].value;
  _ovl05_exploits_section = Module['_ovl05_exploits_section'] = wasmExports['ovl05_exploits_section'].value;
  _ovl05_font_89e_offset = Module['_ovl05_font_89e_offset'] = wasmExports['ovl05_font_89e_offset'].value;
  _ovl05_font_89e_segment = Module['_ovl05_font_89e_segment'] = wasmExports['ovl05_font_89e_segment'].value;
  _ovl05_game_flags_hi = Module['_ovl05_game_flags_hi'] = wasmExports['ovl05_game_flags_hi'].value;
  _ovl05_game_flags_lo = Module['_ovl05_game_flags_lo'] = wasmExports['ovl05_game_flags_lo'].value;
  _ovl05_game_section_name = Module['_ovl05_game_section_name'] = wasmExports['ovl05_game_section_name'].value;
  _ovl05_hof_filename = Module['_ovl05_hof_filename'] = wasmExports['ovl05_hof_filename'].value;
  _ovl05_hof_pct_prefix = Module['_ovl05_hof_pct_prefix'] = wasmExports['ovl05_hof_pct_prefix'].value;
  _ovl05_hof_pct_suffix = Module['_ovl05_hof_pct_suffix'] = wasmExports['ovl05_hof_pct_suffix'].value;
  _ovl05_hof_read_mode = Module['_ovl05_hof_read_mode'] = wasmExports['ovl05_hof_read_mode'].value;
  _ovl05_hof_write_filename = Module['_ovl05_hof_write_filename'] = wasmExports['ovl05_hof_write_filename'].value;
  _ovl05_hof_write_mode = Module['_ovl05_hof_write_mode'] = wasmExports['ovl05_hof_write_mode'].value;
  _ovl05_indep_century = Module['_ovl05_indep_century'] = wasmExports['ovl05_indep_century'].value;
  _ovl05_indep_year_mod100 = Module['_ovl05_indep_year_mod100'] = wasmExports['ovl05_indep_year_mod100'].value;
  _ovl05_independent_section = Module['_ovl05_independent_section'] = wasmExports['ovl05_independent_section'].value;
  _ovl05_input_cancel_flag = Module['_ovl05_input_cancel_flag'] = wasmExports['ovl05_input_cancel_flag'].value;
  _ovl05_labor_summary_ids = Module['_ovl05_labor_summary_ids'] = wasmExports['ovl05_labor_summary_ids'].value;
  _ovl05_names_file = Module['_ovl05_names_file'] = wasmExports['ovl05_names_file'].value;
  _ovl05_nation_colonist_count = Module['_ovl05_nation_colonist_count'] = wasmExports['ovl05_nation_colonist_count'].value;
  _ovl05_nation_colors = Module['_ovl05_nation_colors'] = wasmExports['ovl05_nation_colors'].value;
  _ovl05_nation_name_ids = Module['_ovl05_nation_name_ids'] = wasmExports['ovl05_nation_name_ids'].value;
  _ovl05_nation_name_raw_8d42 = Module['_ovl05_nation_name_raw_8d42'] = wasmExports['ovl05_nation_name_raw_8d42'].value;
  _ovl05_nation_ship_capacity = Module['_ovl05_nation_ship_capacity'] = wasmExports['ovl05_nation_ship_capacity'].value;
  _ovl05_rebel_pct_global = Module['_ovl05_rebel_pct_global'] = wasmExports['ovl05_rebel_pct_global'].value;
  _ovl05_ref_forces = Module['_ovl05_ref_forces'] = wasmExports['ovl05_ref_forces'].value;
  _ovl05_report_bg_prefix = Module['_ovl05_report_bg_prefix'] = wasmExports['ovl05_report_bg_prefix'].value;
  _ovl05_score_prefix = Module['_ovl05_score_prefix'] = wasmExports['ovl05_score_prefix'].value;
  _ovl05_score_section = Module['_ovl05_score_section'] = wasmExports['ovl05_score_section'].value;
  _ovl05_scrollbar_flag_0070 = Module['_ovl05_scrollbar_flag_0070'] = wasmExports['ovl05_scrollbar_flag_0070'].value;
  _ovl05_season_name_ids = Module['_ovl05_season_name_ids'] = wasmExports['ovl05_season_name_ids'].value;
  _ovl05_sprite_artillery = Module['_ovl05_sprite_artillery'] = wasmExports['ovl05_sprite_artillery'].value;
  _ovl05_sprite_cont_army = Module['_ovl05_sprite_cont_army'] = wasmExports['ovl05_sprite_cont_army'].value;
  _ovl05_sprite_cont_cavalry = Module['_ovl05_sprite_cont_cavalry'] = wasmExports['ovl05_sprite_cont_cavalry'].value;
  _ovl05_sprite_man_o_war = Module['_ovl05_sprite_man_o_war'] = wasmExports['ovl05_sprite_man_o_war'].value;
  _ovl05_sprite_ref_cavalry = Module['_ovl05_sprite_ref_cavalry'] = wasmExports['ovl05_sprite_ref_cavalry'].value;
  _ovl05_sprite_ref_regular = Module['_ovl05_sprite_ref_regular'] = wasmExports['ovl05_sprite_ref_regular'].value;
  _ovl05_sprite_table_offset = Module['_ovl05_sprite_table_offset'] = wasmExports['ovl05_sprite_table_offset'].value;
  _ovl05_sprite_table_segment = Module['_ovl05_sprite_table_segment'] = wasmExports['ovl05_sprite_table_segment'].value;
  _ovl05_str_alarm_label = Module['_ovl05_str_alarm_label'] = wasmExports['ovl05_str_alarm_label'].value;
  _ovl05_str_avg_size_label = Module['_ovl05_str_avg_size_label'] = wasmExports['ovl05_str_avg_size_label'].value;
  _ovl05_str_bonus_word = Module['_ovl05_str_bonus_word'] = wasmExports['ovl05_str_bonus_word'].value;
  _ovl05_str_braves_label = Module['_ovl05_str_braves_label'] = wasmExports['ovl05_str_braves_label'].value;
  _ovl05_str_cheat_no_score = Module['_ovl05_str_cheat_no_score'] = wasmExports['ovl05_str_cheat_no_score'].value;
  _ovl05_str_citizens_label = Module['_ovl05_str_citizens_label'] = wasmExports['ovl05_str_citizens_label'].value;
  _ovl05_str_close_button = Module['_ovl05_str_close_button'] = wasmExports['ovl05_str_close_button'].value;
  _ovl05_str_colonies_label = Module['_ovl05_str_colonies_label'] = wasmExports['ovl05_str_colonies_label'].value;
  _ovl05_str_colony_garrison_subtitle = Module['_ovl05_str_colony_garrison_subtitle'] = wasmExports['ovl05_str_colony_garrison_subtitle'].value;
  _ovl05_str_colony_rebel_subtitle = Module['_ovl05_str_colony_rebel_subtitle'] = wasmExports['ovl05_str_colony_rebel_subtitle'].value;
  _ovl05_str_colony_title = Module['_ovl05_str_colony_title'] = wasmExports['ovl05_str_colony_title'].value;
  _ovl05_str_comma_of = Module['_ovl05_str_comma_of'] = wasmExports['ovl05_str_comma_of'].value;
  _ovl05_str_congress_title = Module['_ovl05_str_congress_title'] = wasmExports['ovl05_str_congress_title'].value;
  _ovl05_str_continental_title = Module['_ovl05_str_continental_title'] = wasmExports['ovl05_str_continental_title'].value;
  _ovl05_str_currently_electing = Module['_ovl05_str_currently_electing'] = wasmExports['ovl05_str_currently_electing'].value;
  _ovl05_str_early_indep_label = Module['_ovl05_str_early_indep_label'] = wasmExports['ovl05_str_early_indep_label'].value;
  _ovl05_str_eliminated = Module['_ovl05_str_eliminated'] = wasmExports['ovl05_str_eliminated'].value;
  _ovl05_str_fathers_score_label = Module['_ovl05_str_fathers_score_label'] = wasmExports['ovl05_str_fathers_score_label'].value;
  _ovl05_str_fathers_title = Module['_ovl05_str_fathers_title'] = wasmExports['ovl05_str_fathers_title'].value;
  _ovl05_str_foreign_title = Module['_ovl05_str_foreign_title'] = wasmExports['ovl05_str_foreign_title'].value;
  _ovl05_str_hof_in_word = Module['_ovl05_str_hof_in_word'] = wasmExports['ovl05_str_hof_in_word'].value;
  _ovl05_str_hof_president_word = Module['_ovl05_str_hof_president_word'] = wasmExports['ovl05_str_hof_president_word'].value;
  _ovl05_str_hof_rating_word = Module['_ovl05_str_hof_rating_word'] = wasmExports['ovl05_str_hof_rating_word'].value;
  _ovl05_str_hof_rebel_word = Module['_ovl05_str_hof_rebel_word'] = wasmExports['ovl05_str_hof_rebel_word'].value;
  _ovl05_str_hof_score_word = Module['_ovl05_str_hof_score_word'] = wasmExports['ovl05_str_hof_score_word'].value;
  _ovl05_str_hof_title = Module['_ovl05_str_hof_title'] = wasmExports['ovl05_str_hof_title'].value;
  _ovl05_str_hof_viceroy_word = Module['_ovl05_str_hof_viceroy_word'] = wasmExports['ovl05_str_hof_viceroy_word'].value;
  _ovl05_str_hof_year_word = Module['_ovl05_str_hof_year_word'] = wasmExports['ovl05_str_hof_year_word'].value;
  _ovl05_str_independence_word = Module['_ovl05_str_independence_word'] = wasmExports['ovl05_str_independence_word'].value;
  _ovl05_str_independent_prefix = Module['_ovl05_str_independent_prefix'] = wasmExports['ovl05_str_independent_prefix'].value;
  _ovl05_str_indian_title = Module['_ovl05_str_indian_title'] = wasmExports['ovl05_str_indian_title'].value;
  _ovl05_str_labor_subtitle = Module['_ovl05_str_labor_subtitle'] = wasmExports['ovl05_str_labor_subtitle'].value;
  _ovl05_str_labor_title = Module['_ovl05_str_labor_title'] = wasmExports['ovl05_str_labor_title'].value;
  _ovl05_str_liberty_bonus_label = Module['_ovl05_str_liberty_bonus_label'] = wasmExports['ovl05_str_liberty_bonus_label'].value;
  _ovl05_str_merchant_label = Module['_ovl05_str_merchant_label'] = wasmExports['ovl05_str_merchant_label'].value;
  _ovl05_str_military_label = Module['_ovl05_str_military_label'] = wasmExports['ovl05_str_military_label'].value;
  _ovl05_str_mission_plural = Module['_ovl05_str_mission_plural'] = wasmExports['ovl05_str_mission_plural'].value;
  _ovl05_str_mission_singular = Module['_ovl05_str_mission_singular'] = wasmExports['ovl05_str_mission_singular'].value;
  _ovl05_str_naval_col_cargo = Module['_ovl05_str_naval_col_cargo'] = wasmExports['ovl05_str_naval_col_cargo'].value;
  _ovl05_str_naval_col_dest = Module['_ovl05_str_naval_col_dest'] = wasmExports['ovl05_str_naval_col_dest'].value;
  _ovl05_str_naval_col_location = Module['_ovl05_str_naval_col_location'] = wasmExports['ovl05_str_naval_col_location'].value;
  _ovl05_str_naval_col_ship = Module['_ovl05_str_naval_col_ship'] = wasmExports['ovl05_str_naval_col_ship'].value;
  _ovl05_str_naval_label = Module['_ovl05_str_naval_label'] = wasmExports['ovl05_str_naval_label'].value;
  _ovl05_str_naval_title = Module['_ovl05_str_naval_title'] = wasmExports['ovl05_str_naval_title'].value;
  _ovl05_str_newspaper = Module['_ovl05_str_newspaper'] = wasmExports['ovl05_str_newspaper'].value;
  _ovl05_str_of_2de0 = Module['_ovl05_str_of_2de0'] = wasmExports['ovl05_str_of_2de0'].value;
  _ovl05_str_of_2dee = Module['_ovl05_str_of_2dee'] = wasmExports['ovl05_str_of_2dee'].value;
  _ovl05_str_other_indep_label = Module['_ovl05_str_other_indep_label'] = wasmExports['ovl05_str_other_indep_label'].value;
  _ovl05_str_population_label = Module['_ovl05_str_population_label'] = wasmExports['ovl05_str_population_label'].value;
  _ovl05_str_printing_press = Module['_ovl05_str_printing_press'] = wasmExports['ovl05_str_printing_press'].value;
  _ovl05_str_rebel_label = Module['_ovl05_str_rebel_label'] = wasmExports['ovl05_str_rebel_label'].value;
  _ovl05_str_rebellion_header = Module['_ovl05_str_rebellion_header'] = wasmExports['ovl05_str_rebellion_header'].value;
  _ovl05_str_ref_title = Module['_ovl05_str_ref_title'] = wasmExports['ovl05_str_ref_title'].value;
  _ovl05_str_religious_title = Module['_ovl05_str_religious_title'] = wasmExports['ovl05_str_religious_title'].value;
  _ovl05_str_score_title = Module['_ovl05_str_score_title'] = wasmExports['ovl05_str_score_title'].value;
  _ovl05_str_sentiment_label = Module['_ovl05_str_sentiment_label'] = wasmExports['ovl05_str_sentiment_label'].value;
  _ovl05_str_thousands_suffix = Module['_ovl05_str_thousands_suffix'] = wasmExports['ovl05_str_thousands_suffix'].value;
  _ovl05_str_total_score_label = Module['_ovl05_str_total_score_label'] = wasmExports['ovl05_str_total_score_label'].value;
  _ovl05_str_trade_col_buy = Module['_ovl05_str_trade_col_buy'] = wasmExports['ovl05_str_trade_col_buy'].value;
  _ovl05_str_trade_col_gold = Module['_ovl05_str_trade_col_gold'] = wasmExports['ovl05_str_trade_col_gold'].value;
  _ovl05_str_trade_col_sell = Module['_ovl05_str_trade_col_sell'] = wasmExports['ovl05_str_trade_col_sell'].value;
  _ovl05_str_trade_col_tons = Module['_ovl05_str_trade_col_tons'] = wasmExports['ovl05_str_trade_col_tons'].value;
  _ovl05_str_trade_prices_subtitle = Module['_ovl05_str_trade_prices_subtitle'] = wasmExports['ovl05_str_trade_prices_subtitle'].value;
  _ovl05_str_trade_stock_subtitle = Module['_ovl05_str_trade_stock_subtitle'] = wasmExports['ovl05_str_trade_stock_subtitle'].value;
  _ovl05_str_trade_title = Module['_ovl05_str_trade_title'] = wasmExports['ovl05_str_trade_title'].value;
  _ovl05_str_tribe_defeated = Module['_ovl05_str_tribe_defeated'] = wasmExports['ovl05_str_tribe_defeated'].value;
  _ovl05_str_villages_burned = Module['_ovl05_str_villages_burned'] = wasmExports['ovl05_str_villages_burned'].value;
  _ovl05_string_table_2dba = Module['_ovl05_string_table_2dba'] = wasmExports['ovl05_string_table_2dba'].value;
  _ovl05_text_color_highlight = Module['_ovl05_text_color_highlight'] = wasmExports['ovl05_text_color_highlight'].value;
  _ovl05_text_color_normal = Module['_ovl05_text_color_normal'] = wasmExports['ovl05_text_color_normal'].value;
  _ovl05_text_color_shadow = Module['_ovl05_text_color_shadow'] = wasmExports['ovl05_text_color_shadow'].value;
  _ovl05_text_scratch = Module['_ovl05_text_scratch'] = wasmExports['ovl05_text_scratch'].value;
  _ovl05_unit_goto_x_by_offset = Module['_ovl05_unit_goto_x_by_offset'] = wasmExports['ovl05_unit_goto_x_by_offset'].value;
  _ovl05_unit_goto_y_by_offset = Module['_ovl05_unit_goto_y_by_offset'] = wasmExports['ovl05_unit_goto_y_by_offset'].value;
  _ovl05_unit_order_by_offset = Module['_ovl05_unit_order_by_offset'] = wasmExports['ovl05_unit_order_by_offset'].value;
  _ovl05_unit_owner_by_offset = Module['_ovl05_unit_owner_by_offset'] = wasmExports['ovl05_unit_owner_by_offset'].value;
  _ovl05_unit_type_by_offset = Module['_ovl05_unit_type_by_offset'] = wasmExports['ovl05_unit_type_by_offset'].value;
  _ovl05_unit_type_entry = Module['_ovl05_unit_type_entry'] = wasmExports['ovl05_unit_type_entry'].value;
  _ovl05_unit_x_by_offset = Module['_ovl05_unit_x_by_offset'] = wasmExports['ovl05_unit_x_by_offset'].value;
  _ovl05_unit_y_by_offset = Module['_ovl05_unit_y_by_offset'] = wasmExports['ovl05_unit_y_by_offset'].value;
  _ovl05_village_owner_by_offset = Module['_ovl05_village_owner_by_offset'] = wasmExports['ovl05_village_owner_by_offset'].value;
  _ovl05_woodpan2_name = Module['_ovl05_woodpan2_name'] = wasmExports['ovl05_woodpan2_name'].value;
  _ovl05_woodpanl_name = Module['_ovl05_woodpanl_name'] = wasmExports['ovl05_woodpanl_name'].value;
  _ovl05_zero_digit_str = Module['_ovl05_zero_digit_str'] = wasmExports['ovl05_zero_digit_str'].value;
  _ovl10_bar_accent = Module['_ovl10_bar_accent'] = wasmExports['ovl10_bar_accent'].value;
  _ovl10_bar_background = Module['_ovl10_bar_background'] = wasmExports['ovl10_bar_background'].value;
  _ovl10_bar_normal = Module['_ovl10_bar_normal'] = wasmExports['ovl10_bar_normal'].value;
  _ovl10_bar_pattern_color = Module['_ovl10_bar_pattern_color'] = wasmExports['ovl10_bar_pattern_color'].value;
  _ovl10_bar_solid = Module['_ovl10_bar_solid'] = wasmExports['ovl10_bar_solid'].value;
  _ovl10_char_class = Module['_ovl10_char_class'] = wasmExports['ovl10_char_class'].value;
  _ovl10_group_highlight = Module['_ovl10_group_highlight'] = wasmExports['ovl10_group_highlight'].value;
  _ovl10_group_highlight_pattern = Module['_ovl10_group_highlight_pattern'] = wasmExports['ovl10_group_highlight_pattern'].value;
  _ovl10_item_accent = Module['_ovl10_item_accent'] = wasmExports['ovl10_item_accent'].value;
  _ovl10_item_highlight = Module['_ovl10_item_highlight'] = wasmExports['ovl10_item_highlight'].value;
  _ovl10_item_highlight_pattern = Module['_ovl10_item_highlight_pattern'] = wasmExports['ovl10_item_highlight_pattern'].value;
  _ovl10_item_normal = Module['_ovl10_item_normal'] = wasmExports['ovl10_item_normal'].value;
  _ovl10_item_solid = Module['_ovl10_item_solid'] = wasmExports['ovl10_item_solid'].value;
  _ovl10_palette_resource_name = Module['_ovl10_palette_resource_name'] = wasmExports['ovl10_palette_resource_name'].value;
  _ovl10_panel_background = Module['_ovl10_panel_background'] = wasmExports['ovl10_panel_background'].value;
  _ovl10_panel_border = Module['_ovl10_panel_border'] = wasmExports['ovl10_panel_border'].value;
  _ovl10_panel_pattern_color = Module['_ovl10_panel_pattern_color'] = wasmExports['ovl10_panel_pattern_color'].value;
  _ovl10_screen_surface = Module['_ovl10_screen_surface'] = wasmExports['ovl10_screen_surface'].value;
  _ovl11_indianburn_key = Module['_ovl11_indianburn_key'] = wasmExports['ovl11_indianburn_key'].value;
  _ovl17_building_name_table = Module['_ovl17_building_name_table'] = wasmExports['ovl17_building_name_table'].value;
  _ovl17_terrain_bonus_by_offset = Module['_ovl17_terrain_bonus_by_offset'] = wasmExports['ovl17_terrain_bonus_by_offset'].value;
  _ovl17_tribe_name_table = Module['_ovl17_tribe_name_table'] = wasmExports['ovl17_tribe_name_table'].value;
  _ovl17_unit_holds_by_offset = Module['_ovl17_unit_holds_by_offset'] = wasmExports['ovl17_unit_holds_by_offset'].value;
  _ovl17_unit_name_table = Module['_ovl17_unit_name_table'] = wasmExports['ovl17_unit_name_table'].value;
  _ovl17_unit_type_by_offset = Module['_ovl17_unit_type_by_offset'] = wasmExports['ovl17_unit_type_by_offset'].value;
  _ovl23_game_year = Module['_ovl23_game_year'] = wasmExports['ovl23_game_year'].value;
  _ovl24_line_buffer = Module['_ovl24_line_buffer'] = wasmExports['ovl24_line_buffer'].value;
  _ovl24_record_extension = Module['_ovl24_record_extension'] = wasmExports['ovl24_record_extension'].value;
  _ovl24_record_open_mode = Module['_ovl24_record_open_mode'] = wasmExports['ovl24_record_open_mode'].value;
  _ovl24_token_buffer = Module['_ovl24_token_buffer'] = wasmExports['ovl24_token_buffer'].value;
  _ovl28_chunk_size = Module['_ovl28_chunk_size'] = wasmExports['ovl28_chunk_size'].value;
  _ovl28_codec_decode_a_fn = Module['_ovl28_codec_decode_a_fn'] = wasmExports['ovl28_codec_decode_a_fn'].value;
  _ovl28_codec_decode_a_high = Module['_ovl28_codec_decode_a_high'] = wasmExports['ovl28_codec_decode_a_high'].value;
  _ovl28_codec_decode_a_low = Module['_ovl28_codec_decode_a_low'] = wasmExports['ovl28_codec_decode_a_low'].value;
  _ovl28_codec_decode_b_fn = Module['_ovl28_codec_decode_b_fn'] = wasmExports['ovl28_codec_decode_b_fn'].value;
  _ovl28_codec_decode_b_high = Module['_ovl28_codec_decode_b_high'] = wasmExports['ovl28_codec_decode_b_high'].value;
  _ovl28_codec_decode_b_low = Module['_ovl28_codec_decode_b_low'] = wasmExports['ovl28_codec_decode_b_low'].value;
  _ovl28_codec_encode_a_fn = Module['_ovl28_codec_encode_a_fn'] = wasmExports['ovl28_codec_encode_a_fn'].value;
  _ovl28_codec_encode_a_high = Module['_ovl28_codec_encode_a_high'] = wasmExports['ovl28_codec_encode_a_high'].value;
  _ovl28_codec_encode_a_low = Module['_ovl28_codec_encode_a_low'] = wasmExports['ovl28_codec_encode_a_low'].value;
  _ovl28_codec_encode_b_fn = Module['_ovl28_codec_encode_b_fn'] = wasmExports['ovl28_codec_encode_b_fn'].value;
  _ovl28_codec_encode_b_high = Module['_ovl28_codec_encode_b_high'] = wasmExports['ovl28_codec_encode_b_high'].value;
  _ovl28_codec_encode_b_low = Module['_ovl28_codec_encode_b_low'] = wasmExports['ovl28_codec_encode_b_low'].value;
  _ovl28_codec_encode_direct_fn = Module['_ovl28_codec_encode_direct_fn'] = wasmExports['ovl28_codec_encode_direct_fn'].value;
  _ovl28_codec_encode_direct_high = Module['_ovl28_codec_encode_direct_high'] = wasmExports['ovl28_codec_encode_direct_high'].value;
  _ovl28_codec_encode_direct_low = Module['_ovl28_codec_encode_direct_low'] = wasmExports['ovl28_codec_encode_direct_low'].value;
  _ovl28_codec_encode_memory_fn = Module['_ovl28_codec_encode_memory_fn'] = wasmExports['ovl28_codec_encode_memory_fn'].value;
  _ovl28_codec_encode_memory_high = Module['_ovl28_codec_encode_memory_high'] = wasmExports['ovl28_codec_encode_memory_high'].value;
  _ovl28_codec_encode_memory_low = Module['_ovl28_codec_encode_memory_low'] = wasmExports['ovl28_codec_encode_memory_low'].value;
  _ovl28_codec_kind = Module['_ovl28_codec_kind'] = wasmExports['ovl28_codec_kind'].value;
  _ovl28_codec_state = Module['_ovl28_codec_state'] = wasmExports['ovl28_codec_state'].value;
  _ovl28_external_workspace = Module['_ovl28_external_workspace'] = wasmExports['ovl28_external_workspace'].value;
  _ovl28_external_workspace_high = Module['_ovl28_external_workspace_high'] = wasmExports['ovl28_external_workspace_high'].value;
  _ovl28_external_workspace_low = Module['_ovl28_external_workspace_low'] = wasmExports['ovl28_external_workspace_low'].value;
  _ovl28_filename = Module['_ovl28_filename'] = wasmExports['ovl28_filename'].value;
  _ovl28_header_signature = Module['_ovl28_header_signature'] = wasmExports['ovl28_header_signature'].value;
  _ovl28_input_buffer = Module['_ovl28_input_buffer'] = wasmExports['ovl28_input_buffer'].value;
  _ovl28_input_callback = Module['_ovl28_input_callback'] = wasmExports['ovl28_input_callback'].value;
  _ovl28_input_callback_fn = Module['_ovl28_input_callback_fn'] = wasmExports['ovl28_input_callback_fn'].value;
  _ovl28_input_callback_high = Module['_ovl28_input_callback_high'] = wasmExports['ovl28_input_callback_high'].value;
  _ovl28_input_callback_low = Module['_ovl28_input_callback_low'] = wasmExports['ovl28_input_callback_low'].value;
  _ovl28_input_handle = Module['_ovl28_input_handle'] = wasmExports['ovl28_input_handle'].value;
  _ovl28_new_header_signature = Module['_ovl28_new_header_signature'] = wasmExports['ovl28_new_header_signature'].value;
  _ovl28_open_count = Module['_ovl28_open_count'] = wasmExports['ovl28_open_count'].value;
  _ovl28_output_buffer = Module['_ovl28_output_buffer'] = wasmExports['ovl28_output_buffer'].value;
  _ovl28_output_callback = Module['_ovl28_output_callback'] = wasmExports['ovl28_output_callback'].value;
  _ovl28_output_callback_fn = Module['_ovl28_output_callback_fn'] = wasmExports['ovl28_output_callback_fn'].value;
  _ovl28_output_callback_high = Module['_ovl28_output_callback_high'] = wasmExports['ovl28_output_callback_high'].value;
  _ovl28_output_callback_low = Module['_ovl28_output_callback_low'] = wasmExports['ovl28_output_callback_low'].value;
  _ovl28_output_handle = Module['_ovl28_output_handle'] = wasmExports['ovl28_output_handle'].value;
  _ovl28_read_count = Module['_ovl28_read_count'] = wasmExports['ovl28_read_count'].value;
  _ovl28_read_count_high = Module['_ovl28_read_count_high'] = wasmExports['ovl28_read_count_high'].value;
  _ovl28_read_count_low = Module['_ovl28_read_count_low'] = wasmExports['ovl28_read_count_low'].value;
  _ovl28_read_remaining = Module['_ovl28_read_remaining'] = wasmExports['ovl28_read_remaining'].value;
  _ovl28_read_remaining_high = Module['_ovl28_read_remaining_high'] = wasmExports['ovl28_read_remaining_high'].value;
  _ovl28_read_remaining_low = Module['_ovl28_read_remaining_low'] = wasmExports['ovl28_read_remaining_low'].value;
  _ovl28_workspace = Module['_ovl28_workspace'] = wasmExports['ovl28_workspace'].value;
  _ovl28_workspace_high = Module['_ovl28_workspace_high'] = wasmExports['ovl28_workspace_high'].value;
  _ovl28_workspace_low = Module['_ovl28_workspace_low'] = wasmExports['ovl28_workspace_low'].value;
  _ovl28_workspace_name = Module['_ovl28_workspace_name'] = wasmExports['ovl28_workspace_name'].value;
  _ovl28_workspace_release_callback = Module['_ovl28_workspace_release_callback'] = wasmExports['ovl28_workspace_release_callback'].value;
  _ovl28_workspace_release_callback_high = Module['_ovl28_workspace_release_callback_high'] = wasmExports['ovl28_workspace_release_callback_high'].value;
  _ovl28_workspace_release_callback_low = Module['_ovl28_workspace_release_callback_low'] = wasmExports['ovl28_workspace_release_callback_low'].value;
  _ovl28_workspace_release_proc = Module['_ovl28_workspace_release_proc'] = wasmExports['ovl28_workspace_release_proc'].value;
  _ovl28_write_remaining = Module['_ovl28_write_remaining'] = wasmExports['ovl28_write_remaining'].value;
  _ovl28_write_remaining_high = Module['_ovl28_write_remaining_high'] = wasmExports['ovl28_write_remaining_high'].value;
  _ovl28_write_remaining_low = Module['_ovl28_write_remaining_low'] = wasmExports['ovl28_write_remaining_low'].value;
  _ovl28_written = Module['_ovl28_written'] = wasmExports['ovl28_written'].value;
  _ovl28_written_high = Module['_ovl28_written_high'] = wasmExports['ovl28_written_high'].value;
  _ovl28_written_low = Module['_ovl28_written_low'] = wasmExports['ovl28_written_low'].value;
  _ovl29_additional_error_text = Module['_ovl29_additional_error_text'] = wasmExports['ovl29_additional_error_text'].value;
  _ovl29_alloc_free_hi = Module['_ovl29_alloc_free_hi'] = wasmExports['ovl29_alloc_free_hi'].value;
  _ovl29_alloc_free_lo = Module['_ovl29_alloc_free_lo'] = wasmExports['ovl29_alloc_free_lo'].value;
  _ovl29_alloc_requested_hi = Module['_ovl29_alloc_requested_hi'] = wasmExports['ovl29_alloc_requested_hi'].value;
  _ovl29_alloc_requested_lo = Module['_ovl29_alloc_requested_lo'] = wasmExports['ovl29_alloc_requested_lo'].value;
  _ovl29_blank_report_line = Module['_ovl29_blank_report_line'] = wasmExports['ovl29_blank_report_line'].value;
  _ovl29_blank_warning_line = Module['_ovl29_blank_warning_line'] = wasmExports['ovl29_blank_warning_line'].value;
  _ovl29_bytes_were_free_suffix = Module['_ovl29_bytes_were_free_suffix'] = wasmExports['ovl29_bytes_were_free_suffix'].value;
  _ovl29_bytes_when_only_infix = Module['_ovl29_bytes_when_only_infix'] = wasmExports['ovl29_bytes_when_only_infix'].value;
  _ovl29_data_prefix = Module['_ovl29_data_prefix'] = wasmExports['ovl29_data_prefix'].value;
  _ovl29_error_prefix = Module['_ovl29_error_prefix'] = wasmExports['ovl29_error_prefix'].value;
  _ovl29_errors_db = Module['_ovl29_errors_db'] = wasmExports['ovl29_errors_db'].value;
  _ovl29_has_alloc_failure = Module['_ovl29_has_alloc_failure'] = wasmExports['ovl29_has_alloc_failure'].value;
  _ovl29_last_dos_error = Module['_ovl29_last_dos_error'] = wasmExports['ovl29_last_dos_error'].value;
  _ovl29_line_delimiter = Module['_ovl29_line_delimiter'] = wasmExports['ovl29_line_delimiter'].value;
  _ovl29_lookup_mode = Module['_ovl29_lookup_mode'] = wasmExports['ovl29_lookup_mode'].value;
  _ovl29_min_report_severity = Module['_ovl29_min_report_severity'] = wasmExports['ovl29_min_report_severity'].value;
  _ovl29_module_prefix = Module['_ovl29_module_prefix'] = wasmExports['ovl29_module_prefix'].value;
  _ovl29_modules_db = Module['_ovl29_modules_db'] = wasmExports['ovl29_modules_db'].value;
  _ovl29_recent_dos_error_prefix = Module['_ovl29_recent_dos_error_prefix'] = wasmExports['ovl29_recent_dos_error_prefix'].value;
  _ovl29_recent_memory_check_prefix = Module['_ovl29_recent_memory_check_prefix'] = wasmExports['ovl29_recent_memory_check_prefix'].value;
  _ovl29_report_mode = Module['_ovl29_report_mode'] = wasmExports['ovl29_report_mode'].value;
  _ovl29_separator = Module['_ovl29_separator'] = wasmExports['ovl29_separator'].value;
  _ovl29_stack_use_indicator_prefix = Module['_ovl29_stack_use_indicator_prefix'] = wasmExports['ovl29_stack_use_indicator_prefix'].value;
  _ovl29_tried_to_allocate_prefix = Module['_ovl29_tried_to_allocate_prefix'] = wasmExports['ovl29_tried_to_allocate_prefix'].value;
  _ovl29_warn_general = Module['_ovl29_warn_general'] = wasmExports['ovl29_warn_general'].value;
  _ovl29_warn_special = Module['_ovl29_warn_special'] = wasmExports['ovl29_warn_special'].value;
  _ovl30_cycle_filename = Module['_ovl30_cycle_filename'] = wasmExports['ovl30_cycle_filename'].value;
  _ovl30_cycle_mode = Module['_ovl30_cycle_mode'] = wasmExports['ovl30_cycle_mode'].value;
  _ovl30_cycle_table = Module['_ovl30_cycle_table'] = wasmExports['ovl30_cycle_table'].value;
  _ovl30_cycle_table_header = Module['_ovl30_cycle_table_header'] = wasmExports['ovl30_cycle_table_header'].value;
  _ovl30_debug_file = Module['_ovl30_debug_file'] = wasmExports['ovl30_debug_file'].value;
  _ovl30_debug_section = Module['_ovl30_debug_section'] = wasmExports['ovl30_debug_section'].value;
  _ovl30_debug_value_x = Module['_ovl30_debug_value_x'] = wasmExports['ovl30_debug_value_x'].value;
  _ovl30_debug_value_y = Module['_ovl30_debug_value_y'] = wasmExports['ovl30_debug_value_y'].value;
  _ovl30_debug_value_z = Module['_ovl30_debug_value_z'] = wasmExports['ovl30_debug_value_z'].value;
  _ovl30_font_offset = Module['_ovl30_font_offset'] = wasmExports['ovl30_font_offset'].value;
  _ovl30_font_segment = Module['_ovl30_font_segment'] = wasmExports['ovl30_font_segment'].value;
  _ovl30_label_surface_descriptor = Module['_ovl30_label_surface_descriptor'] = wasmExports['ovl30_label_surface_descriptor'].value;
  _ovl30_label_surface_words = Module['_ovl30_label_surface_words'] = wasmExports['ovl30_label_surface_words'].value;
  _ovl30_loaded_segment = Module['_ovl30_loaded_segment'] = wasmExports['ovl30_loaded_segment'].value;
  _ovl30_log_append_filename = Module['_ovl30_log_append_filename'] = wasmExports['ovl30_log_append_filename'].value;
  _ovl30_log_append_mode = Module['_ovl30_log_append_mode'] = wasmExports['ovl30_log_append_mode'].value;
  _ovl30_log_create_filename = Module['_ovl30_log_create_filename'] = wasmExports['ovl30_log_create_filename'].value;
  _ovl30_log_create_mode = Module['_ovl30_log_create_mode'] = wasmExports['ovl30_log_create_mode'].value;
  _ovl30_log_format = Module['_ovl30_log_format'] = wasmExports['ovl30_log_format'].value;
  _ovl30_log_written = Module['_ovl30_log_written'] = wasmExports['ovl30_log_written'].value;
  _ovl30_palette_mode = Module['_ovl30_palette_mode'] = wasmExports['ovl30_palette_mode'].value;
  _ovl30_palette_update_active = Module['_ovl30_palette_update_active'] = wasmExports['ovl30_palette_update_active'].value;
  _ovl30_tile_height = Module['_ovl30_tile_height'] = wasmExports['ovl30_tile_height'].value;
  _ovl30_tile_shift = Module['_ovl30_tile_shift'] = wasmExports['ovl30_tile_shift'].value;
  _ovl30_tile_width = Module['_ovl30_tile_width'] = wasmExports['ovl30_tile_width'].value;
  _ovl30_use_fast_ports = Module['_ovl30_use_fast_ports'] = wasmExports['ovl30_use_fast_ports'].value;
  _ovl30_use_literal_path = Module['_ovl30_use_literal_path'] = wasmExports['ovl30_use_literal_path'].value;
  _ovl30_word_0184 = Module['_ovl30_word_0184'] = wasmExports['ovl30_word_0184'].value;
  _ovl30_word_0800 = Module['_ovl30_word_0800'] = wasmExports['ovl30_word_0800'].value;
  _ovl30_word_0802 = Module['_ovl30_word_0802'] = wasmExports['ovl30_word_0802'].value;
  _ovl30_word_0804 = Module['_ovl30_word_0804'] = wasmExports['ovl30_word_0804'].value;
  _ovl30_word_0806 = Module['_ovl30_word_0806'] = wasmExports['ovl30_word_0806'].value;
  _ovl30_word_832a = Module['_ovl30_word_832a'] = wasmExports['ovl30_word_832a'].value;
  _ovl30_word_832c = Module['_ovl30_word_832c'] = wasmExports['ovl30_word_832c'].value;
  _owner_format_bytes = Module['_owner_format_bytes'] = wasmExports['owner_format_bytes'].value;
  _palette_mode = Module['_palette_mode'] = wasmExports['palette_mode'].value;
  _palette_update_active = Module['_palette_update_active'] = wasmExports['palette_update_active'].value;
  _panel_aux_mode = Module['_panel_aux_mode'] = wasmExports['panel_aux_mode'].value;
  _panel_cargo_format = Module['_panel_cargo_format'] = wasmExports['panel_cargo_format'].value;
  _panel_cargo_weights = Module['_panel_cargo_weights'] = wasmExports['panel_cargo_weights'].value;
  _panel_colony_name_bytes = Module['_panel_colony_name_bytes'] = wasmExports['panel_colony_name_bytes'].value;
  _panel_colony_special_format = Module['_panel_colony_special_format'] = wasmExports['panel_colony_special_format'].value;
  _panel_current_native = Module['_panel_current_native'] = wasmExports['panel_current_native'].value;
  _panel_cursor_mode = Module['_panel_cursor_mode'] = wasmExports['panel_cursor_mode'].value;
  _panel_debug_flags = Module['_panel_debug_flags'] = wasmExports['panel_debug_flags'].value;
  _panel_dim_color = Module['_panel_dim_color'] = wasmExports['panel_dim_color'].value;
  _panel_footer_format = Module['_panel_footer_format'] = wasmExports['panel_footer_format'].value;
  _panel_footer_y = Module['_panel_footer_y'] = wasmExports['panel_footer_y'].value;
  _panel_fraction_suffix = Module['_panel_fraction_suffix'] = wasmExports['panel_fraction_suffix'].value;
  _panel_gold_format = Module['_panel_gold_format'] = wasmExports['panel_gold_format'].value;
  _panel_header_suffix = Module['_panel_header_suffix'] = wasmExports['panel_header_suffix'].value;
  _panel_label_formats = Module['_panel_label_formats'] = wasmExports['panel_label_formats'].value;
  _panel_location_format = Module['_panel_location_format'] = wasmExports['panel_location_format'].value;
  _panel_nation_formats = Module['_panel_nation_formats'] = wasmExports['panel_nation_formats'].value;
  _panel_nation_header_bytes = Module['_panel_nation_header_bytes'] = wasmExports['panel_nation_header_bytes'].value;
  _panel_nation_location_formats = Module['_panel_nation_location_formats'] = wasmExports['panel_nation_location_formats'].value;
  _panel_nation_treasury_hi_bytes = Module['_panel_nation_treasury_hi_bytes'] = wasmExports['panel_nation_treasury_hi_bytes'].value;
  _panel_nation_treasury_lo_bytes = Module['_panel_nation_treasury_lo_bytes'] = wasmExports['panel_nation_treasury_lo_bytes'].value;
  _panel_native_land_format = Module['_panel_native_land_format'] = wasmExports['panel_native_land_format'].value;
  _panel_native_name_bytes = Module['_panel_native_name_bytes'] = wasmExports['panel_native_name_bytes'].value;
  _panel_native_other_format = Module['_panel_native_other_format'] = wasmExports['panel_native_other_format'].value;
  _panel_native_records = Module['_panel_native_records'] = wasmExports['panel_native_records'].value;
  _panel_native_relation_format = Module['_panel_native_relation_format'] = wasmExports['panel_native_relation_format'].value;
  _panel_order_formats = Module['_panel_order_formats'] = wasmExports['panel_order_formats'].value;
  _panel_overflow_format = Module['_panel_overflow_format'] = wasmExports['panel_overflow_format'].value;
  _panel_profession_formats = Module['_panel_profession_formats'] = wasmExports['panel_profession_formats'].value;
  _panel_resource_formats = Module['_panel_resource_formats'] = wasmExports['panel_resource_formats'].value;
  _panel_reveal_mode = Module['_panel_reveal_mode'] = wasmExports['panel_reveal_mode'].value;
  _panel_rumor_format = Module['_panel_rumor_format'] = wasmExports['panel_rumor_format'].value;
  _panel_season_formats = Module['_panel_season_formats'] = wasmExports['panel_season_formats'].value;
  _panel_show_footer = Module['_panel_show_footer'] = wasmExports['panel_show_footer'].value;
  _panel_show_native_stats = Module['_panel_show_native_stats'] = wasmExports['panel_show_native_stats'].value;
  _panel_sprite_offset = Module['_panel_sprite_offset'] = wasmExports['panel_sprite_offset'].value;
  _panel_sprite_segment = Module['_panel_sprite_segment'] = wasmExports['panel_sprite_segment'].value;
  _panel_stock_format = Module['_panel_stock_format'] = wasmExports['panel_stock_format'].value;
  _panel_strength_format = Module['_panel_strength_format'] = wasmExports['panel_strength_format'].value;
  _panel_surface = Module['_panel_surface'] = wasmExports['panel_surface'].value;
  _panel_tile_flag_a_format = Module['_panel_tile_flag_a_format'] = wasmExports['panel_tile_flag_a_format'].value;
  _panel_tile_flag_b_format = Module['_panel_tile_flag_b_format'] = wasmExports['panel_tile_flag_b_format'].value;
  _panel_tools_format = Module['_panel_tools_format'] = wasmExports['panel_tools_format'].value;
  _panel_tribe_names = Module['_panel_tribe_names'] = wasmExports['panel_tribe_names'].value;
  _panel_unclaimed_format = Module['_panel_unclaimed_format'] = wasmExports['panel_unclaimed_format'].value;
  _panel_unit_cargo4_bytes = Module['_panel_unit_cargo4_bytes'] = wasmExports['panel_unit_cargo4_bytes'].value;
  _panel_unit_cargo_cap_bytes = Module['_panel_unit_cargo_cap_bytes'] = wasmExports['panel_unit_cargo_cap_bytes'].value;
  _panel_unit_display_name_bytes = Module['_panel_unit_display_name_bytes'] = wasmExports['panel_unit_display_name_bytes'].value;
  _panel_unit_goto_x_bytes = Module['_panel_unit_goto_x_bytes'] = wasmExports['panel_unit_goto_x_bytes'].value;
  _panel_unit_goto_y_bytes = Module['_panel_unit_goto_y_bytes'] = wasmExports['panel_unit_goto_y_bytes'].value;
  _panel_unit_holds_bytes = Module['_panel_unit_holds_bytes'] = wasmExports['panel_unit_holds_bytes'].value;
  _panel_unit_order_bytes = Module['_panel_unit_order_bytes'] = wasmExports['panel_unit_order_bytes'].value;
  _panel_unit_owner_bytes = Module['_panel_unit_owner_bytes'] = wasmExports['panel_unit_owner_bytes'].value;
  _panel_unit_profession_bytes = Module['_panel_unit_profession_bytes'] = wasmExports['panel_unit_profession_bytes'].value;
  _panel_unit_selection_mode = Module['_panel_unit_selection_mode'] = wasmExports['panel_unit_selection_mode'].value;
  _panel_unit_type_bytes = Module['_panel_unit_type_bytes'] = wasmExports['panel_unit_type_bytes'].value;
  _panel_unknown_location_format = Module['_panel_unknown_location_format'] = wasmExports['panel_unknown_location_format'].value;
  _panel_view_nation = Module['_panel_view_nation'] = wasmExports['panel_view_nation'].value;
  _panel_village_kinds = Module['_panel_village_kinds'] = wasmExports['panel_village_kinds'].value;
  _panel_village_mission_bytes = Module['_panel_village_mission_bytes'] = wasmExports['panel_village_mission_bytes'].value;
  _panel_village_state_bytes = Module['_panel_village_state_bytes'] = wasmExports['panel_village_state_bytes'].value;
  _panel_village_tribe_bytes = Module['_panel_village_tribe_bytes'] = wasmExports['panel_village_tribe_bytes'].value;
  _pedia_article_font_offset = Module['_pedia_article_font_offset'] = wasmExports['pedia_article_font_offset'].value;
  _pedia_article_font_segment = Module['_pedia_article_font_segment'] = wasmExports['pedia_article_font_segment'].value;
  _pedia_back_buffer = Module['_pedia_back_buffer'] = wasmExports['pedia_back_buffer'].value;
  _pedia_back_offset = Module['_pedia_back_offset'] = wasmExports['pedia_back_offset'].value;
  _pedia_back_segment = Module['_pedia_back_segment'] = wasmExports['pedia_back_segment'].value;
  _pedia_base_yield_label = Module['_pedia_base_yield_label'] = wasmExports['pedia_base_yield_label'].value;
  _pedia_bonus_name_ids = Module['_pedia_bonus_name_ids'] = wasmExports['pedia_bonus_name_ids'].value;
  _pedia_bonus_separator = Module['_pedia_bonus_separator'] = wasmExports['pedia_bonus_separator'].value;
  _pedia_border_inner = Module['_pedia_border_inner'] = wasmExports['pedia_border_inner'].value;
  _pedia_border_outer = Module['_pedia_border_outer'] = wasmExports['pedia_border_outer'].value;
  _pedia_building_prefix = Module['_pedia_building_prefix'] = wasmExports['pedia_building_prefix'].value;
  _pedia_building_records = Module['_pedia_building_records'] = wasmExports['pedia_building_records'].value;
  _pedia_building_sprites_offset = Module['_pedia_building_sprites_offset'] = wasmExports['pedia_building_sprites_offset'].value;
  _pedia_building_sprites_segment = Module['_pedia_building_sprites_segment'] = wasmExports['pedia_building_sprites_segment'].value;
  _pedia_cargo_names = Module['_pedia_cargo_names'] = wasmExports['pedia_cargo_names'].value;
  _pedia_cargo_prefix = Module['_pedia_cargo_prefix'] = wasmExports['pedia_cargo_prefix'].value;
  _pedia_defense_label = Module['_pedia_defense_label'] = wasmExports['pedia_defense_label'].value;
  _pedia_description_y = Module['_pedia_description_y'] = wasmExports['pedia_description_y'].value;
  _pedia_draw_flags = Module['_pedia_draw_flags'] = wasmExports['pedia_draw_flags'].value;
  _pedia_entry_count = Module['_pedia_entry_count'] = wasmExports['pedia_entry_count'].value;
  _pedia_entry_kinds_address = Module['_pedia_entry_kinds_address'] = wasmExports['pedia_entry_kinds_address'].value;
  _pedia_entry_kinds_offset = Module['_pedia_entry_kinds_offset'] = wasmExports['pedia_entry_kinds_offset'].value;
  _pedia_entry_kinds_segment = Module['_pedia_entry_kinds_segment'] = wasmExports['pedia_entry_kinds_segment'].value;
  _pedia_entry_subtypes_address = Module['_pedia_entry_subtypes_address'] = wasmExports['pedia_entry_subtypes_address'].value;
  _pedia_entry_subtypes_offset = Module['_pedia_entry_subtypes_offset'] = wasmExports['pedia_entry_subtypes_offset'].value;
  _pedia_entry_subtypes_segment = Module['_pedia_entry_subtypes_segment'] = wasmExports['pedia_entry_subtypes_segment'].value;
  _pedia_exit_id = Module['_pedia_exit_id'] = wasmExports['pedia_exit_id'].value;
  _pedia_expert_label = Module['_pedia_expert_label'] = wasmExports['pedia_expert_label'].value;
  _pedia_extra_kind_label = Module['_pedia_extra_kind_label'] = wasmExports['pedia_extra_kind_label'].value;
  _pedia_father_prefix = Module['_pedia_father_prefix'] = wasmExports['pedia_father_prefix'].value;
  _pedia_father_records = Module['_pedia_father_records'] = wasmExports['pedia_father_records'].value;
  _pedia_fg = Module['_pedia_fg'] = wasmExports['pedia_fg'].value;
  _pedia_file_name = Module['_pedia_file_name'] = wasmExports['pedia_file_name'].value;
  _pedia_first_column = Module['_pedia_first_column'] = wasmExports['pedia_first_column'].value;
  _pedia_font_offset = Module['_pedia_font_offset'] = wasmExports['pedia_font_offset'].value;
  _pedia_font_segment = Module['_pedia_font_segment'] = wasmExports['pedia_font_segment'].value;
  _pedia_icons_offset = Module['_pedia_icons_offset'] = wasmExports['pedia_icons_offset'].value;
  _pedia_icons_segment = Module['_pedia_icons_segment'] = wasmExports['pedia_icons_segment'].value;
  _pedia_land_yield_label = Module['_pedia_land_yield_label'] = wasmExports['pedia_land_yield_label'].value;
  _pedia_loaded_text = Module['_pedia_loaded_text'] = wasmExports['pedia_loaded_text'].value;
  _pedia_misc_count = Module['_pedia_misc_count'] = wasmExports['pedia_misc_count'].value;
  _pedia_misc_name_ids = Module['_pedia_misc_name_ids'] = wasmExports['pedia_misc_name_ids'].value;
  _pedia_misc_names = Module['_pedia_misc_names'] = wasmExports['pedia_misc_names'].value;
  _pedia_misc_prefix = Module['_pedia_misc_prefix'] = wasmExports['pedia_misc_prefix'].value;
  _pedia_mouse_active = Module['_pedia_mouse_active'] = wasmExports['pedia_mouse_active'].value;
  _pedia_mouse_clicked = Module['_pedia_mouse_clicked'] = wasmExports['pedia_mouse_clicked'].value;
  _pedia_mouse_x = Module['_pedia_mouse_x'] = wasmExports['pedia_mouse_x'].value;
  _pedia_mouse_y = Module['_pedia_mouse_y'] = wasmExports['pedia_mouse_y'].value;
  _pedia_movement_label = Module['_pedia_movement_label'] = wasmExports['pedia_movement_label'].value;
  _pedia_next_page_id = Module['_pedia_next_page_id'] = wasmExports['pedia_next_page_id'].value;
  _pedia_prerequisite_label = Module['_pedia_prerequisite_label'] = wasmExports['pedia_prerequisite_label'].value;
  _pedia_preview_context = Module['_pedia_preview_context'] = wasmExports['pedia_preview_context'].value;
  _pedia_profession_prefix = Module['_pedia_profession_prefix'] = wasmExports['pedia_profession_prefix'].value;
  _pedia_profession_records = Module['_pedia_profession_records'] = wasmExports['pedia_profession_records'].value;
  _pedia_screen = Module['_pedia_screen'] = wasmExports['pedia_screen'].value;
  _pedia_screen_offset = Module['_pedia_screen_offset'] = wasmExports['pedia_screen_offset'].value;
  _pedia_screen_segment = Module['_pedia_screen_segment'] = wasmExports['pedia_screen_segment'].value;
  _pedia_sea_yield_label = Module['_pedia_sea_yield_label'] = wasmExports['pedia_sea_yield_label'].value;
  _pedia_section_name = Module['_pedia_section_name'] = wasmExports['pedia_section_name'].value;
  _pedia_selected_fg = Module['_pedia_selected_fg'] = wasmExports['pedia_selected_fg'].value;
  _pedia_selection_bg = Module['_pedia_selection_bg'] = wasmExports['pedia_selection_bg'].value;
  _pedia_special_bonus_name = Module['_pedia_special_bonus_name'] = wasmExports['pedia_special_bonus_name'].value;
  _pedia_string_ids_address = Module['_pedia_string_ids_address'] = wasmExports['pedia_string_ids_address'].value;
  _pedia_string_ids_offset = Module['_pedia_string_ids_offset'] = wasmExports['pedia_string_ids_offset'].value;
  _pedia_string_ids_segment = Module['_pedia_string_ids_segment'] = wasmExports['pedia_string_ids_segment'].value;
  _pedia_terrain_bonus_index = Module['_pedia_terrain_bonus_index'] = wasmExports['pedia_terrain_bonus_index'].value;
  _pedia_terrain_move = Module['_pedia_terrain_move'] = wasmExports['pedia_terrain_move'].value;
  _pedia_terrain_pattern = Module['_pedia_terrain_pattern'] = wasmExports['pedia_terrain_pattern'].value;
  _pedia_terrain_prefix = Module['_pedia_terrain_prefix'] = wasmExports['pedia_terrain_prefix'].value;
  _pedia_terrain_records = Module['_pedia_terrain_records'] = wasmExports['pedia_terrain_records'].value;
  _pedia_terrain_separator = Module['_pedia_terrain_separator'] = wasmExports['pedia_terrain_separator'].value;
  _pedia_terrain_sprites_offset = Module['_pedia_terrain_sprites_offset'] = wasmExports['pedia_terrain_sprites_offset'].value;
  _pedia_terrain_sprites_segment = Module['_pedia_terrain_sprites_segment'] = wasmExports['pedia_terrain_sprites_segment'].value;
  _pedia_terrain_yields = Module['_pedia_terrain_yields'] = wasmExports['pedia_terrain_yields'].value;
  _pedia_text_font_offset = Module['_pedia_text_font_offset'] = wasmExports['pedia_text_font_offset'].value;
  _pedia_text_font_segment = Module['_pedia_text_font_segment'] = wasmExports['pedia_text_font_segment'].value;
  _pedia_tile_graphics_offset = Module['_pedia_tile_graphics_offset'] = wasmExports['pedia_tile_graphics_offset'].value;
  _pedia_tile_graphics_segment = Module['_pedia_tile_graphics_segment'] = wasmExports['pedia_tile_graphics_segment'].value;
  _pedia_title_id = Module['_pedia_title_id'] = wasmExports['pedia_title_id'].value;
  _pedia_topic_name = Module['_pedia_topic_name'] = wasmExports['pedia_topic_name'].value;
  _pedia_unit_cargo_cap = Module['_pedia_unit_cargo_cap'] = wasmExports['pedia_unit_cargo_cap'].value;
  _pedia_unit_count = Module['_pedia_unit_count'] = wasmExports['pedia_unit_count'].value;
  _pedia_unit_flags = Module['_pedia_unit_flags'] = wasmExports['pedia_unit_flags'].value;
  _pedia_unit_orders = Module['_pedia_unit_orders'] = wasmExports['pedia_unit_orders'].value;
  _pedia_unit_prefix = Module['_pedia_unit_prefix'] = wasmExports['pedia_unit_prefix'].value;
  _pedia_unit_stat2_label = Module['_pedia_unit_stat2_label'] = wasmExports['pedia_unit_stat2_label'].value;
  _pedia_unit_stat3_label = Module['_pedia_unit_stat3_label'] = wasmExports['pedia_unit_stat3_label'].value;
  _pedia_unit_stat4_label = Module['_pedia_unit_stat4_label'] = wasmExports['pedia_unit_stat4_label'].value;
  _pedia_unit_stat5_label = Module['_pedia_unit_stat5_label'] = wasmExports['pedia_unit_stat5_label'].value;
  _pedia_unit_stats_heading = Module['_pedia_unit_stats_heading'] = wasmExports['pedia_unit_stats_heading'].value;
  _pedia_unit_status_detail = Module['_pedia_unit_status_detail'] = wasmExports['pedia_unit_status_detail'].value;
  _pedia_unit_status_label = Module['_pedia_unit_status_label'] = wasmExports['pedia_unit_status_label'].value;
  _pedia_unit_type_records = Module['_pedia_unit_type_records'] = wasmExports['pedia_unit_type_records'].value;
  _pedia_unit_types = Module['_pedia_unit_types'] = wasmExports['pedia_unit_types'].value;
  _pedia_unit_variants = Module['_pedia_unit_variants'] = wasmExports['pedia_unit_variants'].value;
  _pedia_unknown_cargo_label = Module['_pedia_unknown_cargo_label'] = wasmExports['pedia_unknown_cargo_label'].value;
  _pedia_wood_panel_name = Module['_pedia_wood_panel_name'] = wasmExports['pedia_wood_panel_name'].value;
  _pedia_yield_detail_label = Module['_pedia_yield_detail_label'] = wasmExports['pedia_yield_detail_label'].value;
  _pedia_yield_suffix_label = Module['_pedia_yield_suffix_label'] = wasmExports['pedia_yield_suffix_label'].value;
  _pickmusic_key = Module['_pickmusic_key'] = wasmExports['pickmusic_key'].value;
  _planning_best_cargo = Module['_planning_best_cargo'] = wasmExports['planning_best_cargo'].value;
  _planning_best_cargo_score = Module['_planning_best_cargo_score'] = wasmExports['planning_best_cargo_score'].value;
  _planning_bonus_accumulator = Module['_planning_bonus_accumulator'] = wasmExports['planning_bonus_accumulator'].value;
  _planning_food_baseline = Module['_planning_food_baseline'] = wasmExports['planning_food_baseline'].value;
  _player_array = Module['_player_array'] = wasmExports['player_array'].value;
  _player_is_ai_by_offset = Module['_player_is_ai_by_offset'] = wasmExports['player_is_ai_by_offset'].value;
  _player_start_word_at_offset = Module['_player_start_word_at_offset'] = wasmExports['player_start_word_at_offset'].value;
  _player_status_table = Module['_player_status_table'] = wasmExports['player_status_table'].value;
  _player_status_table2 = Module['_player_status_table2'] = wasmExports['player_status_table2'].value;
  _pop_score_table = Module['_pop_score_table'] = wasmExports['pop_score_table'].value;
  _preserve_allocation_name = Module['_preserve_allocation_name'] = wasmExports['preserve_allocation_name'].value;
  _preserved_rectangle = Module['_preserved_rectangle'] = wasmExports['preserved_rectangle'].value;
  _preserved_rectangle_address_high = Module['_preserved_rectangle_address_high'] = wasmExports['preserved_rectangle_address_high'].value;
  _preserved_rectangle_address_low = Module['_preserved_rectangle_address_low'] = wasmExports['preserved_rectangle_address_low'].value;
  _preserved_rectangle_record = Module['_preserved_rectangle_record'] = wasmExports['preserved_rectangle_record'].value;
  _prev_mouse_x = Module['_prev_mouse_x'] = wasmExports['prev_mouse_x'].value;
  _prev_mouse_y = Module['_prev_mouse_y'] = wasmExports['prev_mouse_y'].value;
  _prod_delta_table = Module['_prod_delta_table'] = wasmExports['prod_delta_table'].value;
  _production_cache_scratch_a = Module['_production_cache_scratch_a'] = wasmExports['production_cache_scratch_a'].value;
  _production_cache_scratch_b = Module['_production_cache_scratch_b'] = wasmExports['production_cache_scratch_b'].value;
  _production_query_colonist_slot = Module['_production_query_colonist_slot'] = wasmExports['production_query_colonist_slot'].value;
  _profession_cargo_map = Module['_profession_cargo_map'] = wasmExports['profession_cargo_map'].value;
  _profession_field_04_at_offset = Module['_profession_field_04_at_offset'] = wasmExports['profession_field_04_at_offset'].value;
  _profession_field_06_at_offset = Module['_profession_field_06_at_offset'] = wasmExports['profession_field_06_at_offset'].value;
  _profession_name_a_at_offset = Module['_profession_name_a_at_offset'] = wasmExports['profession_name_a_at_offset'].value;
  _profession_name_b_at_offset = Module['_profession_name_b_at_offset'] = wasmExports['profession_name_b_at_offset'].value;
  _profession_names_by_offset = Module['_profession_names_by_offset'] = wasmExports['profession_names_by_offset'].value;
  _raw_byte_0383 = Module['_raw_byte_0383'] = wasmExports['raw_byte_0383'].value;
  _raw_byte_0584 = Module['_raw_byte_0584'] = wasmExports['raw_byte_0584'].value;
  _raw_timer_tick_hi = Module['_raw_timer_tick_hi'] = wasmExports['raw_timer_tick_hi'].value;
  _raw_timer_tick_lo = Module['_raw_timer_tick_lo'] = wasmExports['raw_timer_tick_lo'].value;
  _rebel_percent_global = Module['_rebel_percent_global'] = wasmExports['rebel_percent_global'].value;
  _rebel_sentiment_decade = Module['_rebel_sentiment_decade'] = wasmExports['rebel_sentiment_decade'].value;
  _rebel_sentiment_pct_word = Module['_rebel_sentiment_pct_word'] = wasmExports['rebel_sentiment_pct_word'].value;
  _rebel_unrest_label = Module['_rebel_unrest_label'] = wasmExports['rebel_unrest_label'].value;
  _render_busy = Module['_render_busy'] = wasmExports['render_busy'].value;
  _render_suppressed = Module['_render_suppressed'] = wasmExports['render_suppressed'].value;
  _render_units = Module['_render_units'] = wasmExports['render_units'].value;
  _report_data_0000 = Module['_report_data_0000'] = wasmExports['report_data_0000'].value;
  _report_population_count_format = Module['_report_population_count_format'] = wasmExports['report_population_count_format'].value;
  _report_sprite_x = Module['_report_sprite_x'] = wasmExports['report_sprite_x'].value;
  _report_sprite_y = Module['_report_sprite_y'] = wasmExports['report_sprite_y'].value;
  _report_surface_offset = Module['_report_surface_offset'] = wasmExports['report_surface_offset'].value;
  _report_surface_segment = Module['_report_surface_segment'] = wasmExports['report_surface_segment'].value;
  _resource_allocation_prefix = Module['_resource_allocation_prefix'] = wasmExports['resource_allocation_prefix'].value;
  _resource_arena_base = Module['_resource_arena_base'] = wasmExports['resource_arena_base'].value;
  _resource_arena_base_low = Module['_resource_arena_base_low'] = wasmExports['resource_arena_base_low'].value;
  _resource_arena_cursor = Module['_resource_arena_cursor'] = wasmExports['resource_arena_cursor'].value;
  _resource_arena_cursor_high = Module['_resource_arena_cursor_high'] = wasmExports['resource_arena_cursor_high'].value;
  _resource_arena_cursor_low = Module['_resource_arena_cursor_low'] = wasmExports['resource_arena_cursor_low'].value;
  _resource_arena_load_count = Module['_resource_arena_load_count'] = wasmExports['resource_arena_load_count'].value;
  _resource_arena_offer = Module['_resource_arena_offer'] = wasmExports['resource_arena_offer'].value;
  _resource_arena_offer_high = Module['_resource_arena_offer_high'] = wasmExports['resource_arena_offer_high'].value;
  _resource_arena_offer_low = Module['_resource_arena_offer_low'] = wasmExports['resource_arena_offer_low'].value;
  _resource_arena_offer_size = Module['_resource_arena_offer_size'] = wasmExports['resource_arena_offer_size'].value;
  _resource_arena_offer_size_high = Module['_resource_arena_offer_size_high'] = wasmExports['resource_arena_offer_size_high'].value;
  _resource_arena_offer_size_low = Module['_resource_arena_offer_size_low'] = wasmExports['resource_arena_offer_size_low'].value;
  _resource_arena_remaining = Module['_resource_arena_remaining'] = wasmExports['resource_arena_remaining'].value;
  _resource_arena_remaining_high = Module['_resource_arena_remaining_high'] = wasmExports['resource_arena_remaining_high'].value;
  _resource_arena_remaining_low = Module['_resource_arena_remaining_low'] = wasmExports['resource_arena_remaining_low'].value;
  _resource_blob_extension = Module['_resource_blob_extension'] = wasmExports['resource_blob_extension'].value;
  _resource_blob_mode = Module['_resource_blob_mode'] = wasmExports['resource_blob_mode'].value;
  _resource_building_address = Module['_resource_building_address'] = wasmExports['resource_building_address'].value;
  _resource_building_address_low = Module['_resource_building_address_low'] = wasmExports['resource_building_address_low'].value;
  _resource_building_name = Module['_resource_building_name'] = wasmExports['resource_building_name'].value;
  _resource_context_code = Module['_resource_context_code'] = wasmExports['resource_context_code'].value;
  _resource_default_extension = Module['_resource_default_extension'] = wasmExports['resource_default_extension'].value;
  _resource_icons_address = Module['_resource_icons_address'] = wasmExports['resource_icons_address'].value;
  _resource_icons_address_low = Module['_resource_icons_address_low'] = wasmExports['resource_icons_address_low'].value;
  _resource_icons_name = Module['_resource_icons_name'] = wasmExports['resource_icons_name'].value;
  _resource_load_status = Module['_resource_load_status'] = wasmExports['resource_load_status'].value;
  _resource_palette_destination = Module['_resource_palette_destination'] = wasmExports['resource_palette_destination'].value;
  _resource_palette_extension = Module['_resource_palette_extension'] = wasmExports['resource_palette_extension'].value;
  _resource_palette_mode = Module['_resource_palette_mode'] = wasmExports['resource_palette_mode'].value;
  _resource_phys0_address = Module['_resource_phys0_address'] = wasmExports['resource_phys0_address'].value;
  _resource_phys0_address_low = Module['_resource_phys0_address_low'] = wasmExports['resource_phys0_address_low'].value;
  _resource_phys0_default = Module['_resource_phys0_default'] = wasmExports['resource_phys0_default'].value;
  _resource_phys0_default_high = Module['_resource_phys0_default_high'] = wasmExports['resource_phys0_default_high'].value;
  _resource_phys0_default_low = Module['_resource_phys0_default_low'] = wasmExports['resource_phys0_default_low'].value;
  _resource_phys0_name = Module['_resource_phys0_name'] = wasmExports['resource_phys0_name'].value;
  _resource_read_mode = Module['_resource_read_mode'] = wasmExports['resource_read_mode'].value;
  _resource_requested_bytes = Module['_resource_requested_bytes'] = wasmExports['resource_requested_bytes'].value;
  _resource_requested_bytes_high = Module['_resource_requested_bytes_high'] = wasmExports['resource_requested_bytes_high'].value;
  _resource_requested_bytes_low = Module['_resource_requested_bytes_low'] = wasmExports['resource_requested_bytes_low'].value;
  _resource_seed = Module['_resource_seed'] = wasmExports['resource_seed'].value;
  _resource_table_extension = Module['_resource_table_extension'] = wasmExports['resource_table_extension'].value;
  _resource_table_mode = Module['_resource_table_mode'] = wasmExports['resource_table_mode'].value;
  _resource_weights = Module['_resource_weights'] = wasmExports['resource_weights'].value;
  _resource_work_tally = Module['_resource_work_tally'] = wasmExports['resource_work_tally'].value;
  _retain_preserved_rectangle = Module['_retain_preserved_rectangle'] = wasmExports['retain_preserved_rectangle'].value;
  _reveal_all = Module['_reveal_all'] = wasmExports['reveal_all'].value;
  _route_resource_names = Module['_route_resource_names'] = wasmExports['route_resource_names'].value;
  _royal_background_surface = Module['_royal_background_surface'] = wasmExports['royal_background_surface'].value;
  _royal_font_key = Module['_royal_font_key'] = wasmExports['royal_font_key'].value;
  _royal_force_counts = Module['_royal_force_counts'] = wasmExports['royal_force_counts'].value;
  _rule_link_category_at_offset = Module['_rule_link_category_at_offset'] = wasmExports['rule_link_category_at_offset'].value;
  _rule_link_extra_at_offset = Module['_rule_link_extra_at_offset'] = wasmExports['rule_link_extra_at_offset'].value;
  _rule_link_flags_at_offset = Module['_rule_link_flags_at_offset'] = wasmExports['rule_link_flags_at_offset'].value;
  _rule_link_kind_at_offset = Module['_rule_link_kind_at_offset'] = wasmExports['rule_link_kind_at_offset'].value;
  _rule_link_successor_at_offset = Module['_rule_link_successor_at_offset'] = wasmExports['rule_link_successor_at_offset'].value;
  _save_block_0336 = Module['_save_block_0336'] = wasmExports['save_block_0336'].value;
  _save_block_5ad6 = Module['_save_block_5ad6'] = wasmExports['save_block_5ad6'].value;
  _save_block_8cfc = Module['_save_block_8cfc'] = wasmExports['save_block_8cfc'].value;
  _save_block_9180 = Module['_save_block_9180'] = wasmExports['save_block_9180'].value;
  _save_block_9184 = Module['_save_block_9184'] = wasmExports['save_block_9184'].value;
  _save_block_918c = Module['_save_block_918c'] = wasmExports['save_block_918c'].value;
  _save_block_91cc = Module['_save_block_91cc'] = wasmExports['save_block_91cc'].value;
  _save_block_924c = Module['_save_block_924c'] = wasmExports['save_block_924c'].value;
  _save_block_9408 = Module['_save_block_9408'] = wasmExports['save_block_9408'].value;
  _save_block_940c = Module['_save_block_940c'] = wasmExports['save_block_940c'].value;
  _save_block_9410 = Module['_save_block_9410'] = wasmExports['save_block_9410'].value;
  _save_block_9414 = Module['_save_block_9414'] = wasmExports['save_block_9414'].value;
  _save_block_9418 = Module['_save_block_9418'] = wasmExports['save_block_9418'].value;
  _save_block_941c = Module['_save_block_941c'] = wasmExports['save_block_941c'].value;
  _save_block_9424 = Module['_save_block_9424'] = wasmExports['save_block_9424'].value;
  _save_block_9428 = Module['_save_block_9428'] = wasmExports['save_block_9428'].value;
  _save_block_942c = Module['_save_block_942c'] = wasmExports['save_block_942c'].value;
  _save_block_944e = Module['_save_block_944e'] = wasmExports['save_block_944e'].value;
  _save_block_947e = Module['_save_block_947e'] = wasmExports['save_block_947e'].value;
  _save_block_948e = Module['_save_block_948e'] = wasmExports['save_block_948e'].value;
  _save_block_94a6 = Module['_save_block_94a6'] = wasmExports['save_block_94a6'].value;
  _save_block_94e6 = Module['_save_block_94e6'] = wasmExports['save_block_94e6'].value;
  _save_block_9526 = Module['_save_block_9526'] = wasmExports['save_block_9526'].value;
  _save_block_9572 = Module['_save_block_9572'] = wasmExports['save_block_9572'].value;
  _save_block_95b2 = Module['_save_block_95b2'] = wasmExports['save_block_95b2'].value;
  _save_block_95f2 = Module['_save_block_95f2'] = wasmExports['save_block_95f2'].value;
  _save_block_9622 = Module['_save_block_9622'] = wasmExports['save_block_9622'].value;
  _save_block_962a = Module['_save_block_962a'] = wasmExports['save_block_962a'].value;
  _save_error_key = Module['_save_error_key'] = wasmExports['save_error_key'].value;
  _save_format_selector = Module['_save_format_selector'] = wasmExports['save_format_selector'].value;
  _save_format_version = Module['_save_format_version'] = wasmExports['save_format_version'].value;
  _save_good_key = Module['_save_good_key'] = wasmExports['save_good_key'].value;
  _save_inspect_mode = Module['_save_inspect_mode'] = wasmExports['save_inspect_mode'].value;
  _save_map_dimensions = Module['_save_map_dimensions'] = wasmExports['save_map_dimensions'].value;
  _save_mem_key = Module['_save_mem_key'] = wasmExports['save_mem_key'].value;
  _save_memory_key = Module['_save_memory_key'] = wasmExports['save_memory_key'].value;
  _save_player_control_at_offset = Module['_save_player_control_at_offset'] = wasmExports['save_player_control_at_offset'].value;
  _save_read_mode = Module['_save_read_mode'] = wasmExports['save_read_mode'].value;
  _save_slot_occupied = Module['_save_slot_occupied'] = wasmExports['save_slot_occupied'].value;
  _save_summary_format_id = Module['_save_summary_format_id'] = wasmExports['save_summary_format_id'].value;
  _save_write_mode = Module['_save_write_mode'] = wasmExports['save_write_mode'].value;
  _saved_conventional_low_water = Module['_saved_conventional_low_water'] = wasmExports['saved_conventional_low_water'].value;
  _saved_extended_low_water = Module['_saved_extended_low_water'] = wasmExports['saved_extended_low_water'].value;
  _saved_video_mode = Module['_saved_video_mode'] = wasmExports['saved_video_mode'].value;
  _scaled_cursor_x = Module['_scaled_cursor_x'] = wasmExports['scaled_cursor_x'].value;
  _scaled_cursor_y = Module['_scaled_cursor_y'] = wasmExports['scaled_cursor_y'].value;
  _score_difficulty_byte = Module['_score_difficulty_byte'] = wasmExports['score_difficulty_byte'].value;
  _scored_unit_count = Module['_scored_unit_count'] = wasmExports['scored_unit_count'].value;
  _screen_height = Module['_screen_height'] = wasmExports['screen_height'].value;
  _screen_width = Module['_screen_width'] = wasmExports['screen_width'].value;
  _scroll_x = Module['_scroll_x'] = wasmExports['scroll_x'].value;
  _scroll_y = Module['_scroll_y'] = wasmExports['scroll_y'].value;
  _season_format_bytes = Module['_season_format_bytes'] = wasmExports['season_format_bytes'].value;
  _seg000_anim_save_surface = Module['_seg000_anim_save_surface'] = wasmExports['seg000_anim_save_surface'].value;
  _seg000_animation_render_scale = Module['_seg000_animation_render_scale'] = wasmExports['seg000_animation_render_scale'].value;
  _seg000_back_buffer_offset = Module['_seg000_back_buffer_offset'] = wasmExports['seg000_back_buffer_offset'].value;
  _seg000_back_buffer_segment = Module['_seg000_back_buffer_segment'] = wasmExports['seg000_back_buffer_segment'].value;
  _seg000_back_surface = Module['_seg000_back_surface'] = wasmExports['seg000_back_surface'].value;
  _seg000_colonies = Module['_seg000_colonies'] = wasmExports['seg000_colonies'].value;
  _seg000_cursor_grid_offset_x = Module['_seg000_cursor_grid_offset_x'] = wasmExports['seg000_cursor_grid_offset_x'].value;
  _seg000_cursor_grid_offset_y = Module['_seg000_cursor_grid_offset_y'] = wasmExports['seg000_cursor_grid_offset_y'].value;
  _seg000_default_font_resource = Module['_seg000_default_font_resource'] = wasmExports['seg000_default_font_resource'].value;
  _seg000_default_text_background = Module['_seg000_default_text_background'] = wasmExports['seg000_default_text_background'].value;
  _seg000_default_text_foreground = Module['_seg000_default_text_foreground'] = wasmExports['seg000_default_text_foreground'].value;
  _seg000_dialog_append_suffix = Module['_seg000_dialog_append_suffix'] = wasmExports['seg000_dialog_append_suffix'].value;
  _seg000_dialog_font_offset = Module['_seg000_dialog_font_offset'] = wasmExports['seg000_dialog_font_offset'].value;
  _seg000_dialog_font_segment = Module['_seg000_dialog_font_segment'] = wasmExports['seg000_dialog_font_segment'].value;
  _seg000_dialog_input_flag = Module['_seg000_dialog_input_flag'] = wasmExports['seg000_dialog_input_flag'].value;
  _seg000_dialog_text_buffer = Module['_seg000_dialog_text_buffer'] = wasmExports['seg000_dialog_text_buffer'].value;
  _seg000_dispatch_suffix_50 = Module['_seg000_dispatch_suffix_50'] = wasmExports['seg000_dispatch_suffix_50'].value;
  _seg000_dispatch_suffix_52 = Module['_seg000_dispatch_suffix_52'] = wasmExports['seg000_dispatch_suffix_52'].value;
  _seg000_dispatch_suffix_55 = Module['_seg000_dispatch_suffix_55'] = wasmExports['seg000_dispatch_suffix_55'].value;
  _seg000_dispatch_suffix_58 = Module['_seg000_dispatch_suffix_58'] = wasmExports['seg000_dispatch_suffix_58'].value;
  _seg000_dispatch_suffix_5c = Module['_seg000_dispatch_suffix_5c'] = wasmExports['seg000_dispatch_suffix_5c'].value;
  _seg000_dispatch_suffix_5e = Module['_seg000_dispatch_suffix_5e'] = wasmExports['seg000_dispatch_suffix_5e'].value;
  _seg000_dispatch_suffix_60 = Module['_seg000_dispatch_suffix_60'] = wasmExports['seg000_dispatch_suffix_60'].value;
  _seg000_dispatch_suffix_62 = Module['_seg000_dispatch_suffix_62'] = wasmExports['seg000_dispatch_suffix_62'].value;
  _seg000_dispatch_suffix_64 = Module['_seg000_dispatch_suffix_64'] = wasmExports['seg000_dispatch_suffix_64'].value;
  _seg000_dispatch_suffix_66 = Module['_seg000_dispatch_suffix_66'] = wasmExports['seg000_dispatch_suffix_66'].value;
  _seg000_dispatch_suffix_68 = Module['_seg000_dispatch_suffix_68'] = wasmExports['seg000_dispatch_suffix_68'].value;
  _seg000_dispatch_suffix_6a = Module['_seg000_dispatch_suffix_6a'] = wasmExports['seg000_dispatch_suffix_6a'].value;
  _seg000_display_list_counts = Module['_seg000_display_list_counts'] = wasmExports['seg000_display_list_counts'].value;
  _seg000_display_list_entries = Module['_seg000_display_list_entries'] = wasmExports['seg000_display_list_entries'].value;
  _seg000_display_list_secondary = Module['_seg000_display_list_secondary'] = wasmExports['seg000_display_list_secondary'].value;
  _seg000_event_flag_bytes = Module['_seg000_event_flag_bytes'] = wasmExports['seg000_event_flag_bytes'].value;
  _seg000_font_secondary_resource = Module['_seg000_font_secondary_resource'] = wasmExports['seg000_font_secondary_resource'].value;
  _seg000_font_table = Module['_seg000_font_table'] = wasmExports['seg000_font_table'].value;
  _seg000_format_render_text_suffix = Module['_seg000_format_render_text_suffix'] = wasmExports['seg000_format_render_text_suffix'].value;
  _seg000_game_options_high = Module['_seg000_game_options_high'] = wasmExports['seg000_game_options_high'].value;
  _seg000_game_options_low = Module['_seg000_game_options_low'] = wasmExports['seg000_game_options_low'].value;
  _seg000_intro_caption_buffer = Module['_seg000_intro_caption_buffer'] = wasmExports['seg000_intro_caption_buffer'].value;
  _seg000_intro_dialog_prefix = Module['_seg000_intro_dialog_prefix'] = wasmExports['seg000_intro_dialog_prefix'].value;
  _seg000_intro_difficulty_resources = Module['_seg000_intro_difficulty_resources'] = wasmExports['seg000_intro_difficulty_resources'].value;
  _seg000_intro_display_enabled = Module['_seg000_intro_display_enabled'] = wasmExports['seg000_intro_display_enabled'].value;
  _seg000_intro_display_restore = Module['_seg000_intro_display_restore'] = wasmExports['seg000_intro_display_restore'].value;
  _seg000_intro_done = Module['_seg000_intro_done'] = wasmExports['seg000_intro_done'].value;
  _seg000_intro_filename_prefix = Module['_seg000_intro_filename_prefix'] = wasmExports['seg000_intro_filename_prefix'].value;
  _seg000_intro_last_tick_high = Module['_seg000_intro_last_tick_high'] = wasmExports['seg000_intro_last_tick_high'].value;
  _seg000_intro_last_tick_low = Module['_seg000_intro_last_tick_low'] = wasmExports['seg000_intro_last_tick_low'].value;
  _seg000_intro_nation_resources = Module['_seg000_intro_nation_resources'] = wasmExports['seg000_intro_nation_resources'].value;
  _seg000_intro_record_name = Module['_seg000_intro_record_name'] = wasmExports['seg000_intro_record_name'].value;
  _seg000_intro_slide_count = Module['_seg000_intro_slide_count'] = wasmExports['seg000_intro_slide_count'].value;
  _seg000_intro_style_flags = Module['_seg000_intro_style_flags'] = wasmExports['seg000_intro_style_flags'].value;
  _seg000_intro_surface = Module['_seg000_intro_surface'] = wasmExports['seg000_intro_surface'].value;
  _seg000_intro_text_filename = Module['_seg000_intro_text_filename'] = wasmExports['seg000_intro_text_filename'].value;
  _seg000_intro_text_x = Module['_seg000_intro_text_x'] = wasmExports['seg000_intro_text_x'].value;
  _seg000_intro_text_y = Module['_seg000_intro_text_y'] = wasmExports['seg000_intro_text_y'].value;
  _seg000_intro_zero_digit = Module['_seg000_intro_zero_digit'] = wasmExports['seg000_intro_zero_digit'].value;
  _seg000_midi_enabled = Module['_seg000_midi_enabled'] = wasmExports['seg000_midi_enabled'].value;
  _seg000_mouse_present_display = Module['_seg000_mouse_present_display'] = wasmExports['seg000_mouse_present_display'].value;
  _seg000_music_phase_seed = Module['_seg000_music_phase_seed'] = wasmExports['seg000_music_phase_seed'].value;
  _seg000_music_requested_track = Module['_seg000_music_requested_track'] = wasmExports['seg000_music_requested_track'].value;
  _seg000_music_saved_era = Module['_seg000_music_saved_era'] = wasmExports['seg000_music_saved_era'].value;
  _seg000_music_tempo_seed = Module['_seg000_music_tempo_seed'] = wasmExports['seg000_music_tempo_seed'].value;
  _seg000_nation_colors = Module['_seg000_nation_colors'] = wasmExports['seg000_nation_colors'].value;
  _seg000_normal_font_offset = Module['_seg000_normal_font_offset'] = wasmExports['seg000_normal_font_offset'].value;
  _seg000_normal_font_segment = Module['_seg000_normal_font_segment'] = wasmExports['seg000_normal_font_segment'].value;
  _seg000_scrollbar_list_count = Module['_seg000_scrollbar_list_count'] = wasmExports['seg000_scrollbar_list_count'].value;
  _seg000_scrollbar_number_indicators = Module['_seg000_scrollbar_number_indicators'] = wasmExports['seg000_scrollbar_number_indicators'].value;
  _seg000_sprite_table_offset = Module['_seg000_sprite_table_offset'] = wasmExports['seg000_sprite_table_offset'].value;
  _seg000_sprite_table_segment = Module['_seg000_sprite_table_segment'] = wasmExports['seg000_sprite_table_segment'].value;
  _seg000_text_buffer_descriptor = Module['_seg000_text_buffer_descriptor'] = wasmExports['seg000_text_buffer_descriptor'].value;
  _seg000_text_buffer_entry_count = Module['_seg000_text_buffer_entry_count'] = wasmExports['seg000_text_buffer_entry_count'].value;
  _seg000_tile_height = Module['_seg000_tile_height'] = wasmExports['seg000_tile_height'].value;
  _seg000_tile_width = Module['_seg000_tile_width'] = wasmExports['seg000_tile_width'].value;
  _seg000_timed_input_deadline_high = Module['_seg000_timed_input_deadline_high'] = wasmExports['seg000_timed_input_deadline_high'].value;
  _seg000_timed_input_deadline_low = Module['_seg000_timed_input_deadline_low'] = wasmExports['seg000_timed_input_deadline_low'].value;
  _seg000_timer_animation_enabled = Module['_seg000_timer_animation_enabled'] = wasmExports['seg000_timer_animation_enabled'].value;
  _seg000_timer_previous_buttons_low = Module['_seg000_timer_previous_buttons_low'] = wasmExports['seg000_timer_previous_buttons_low'].value;
  _seg000_tribe_colors = Module['_seg000_tribe_colors'] = wasmExports['seg000_tribe_colors'].value;
  _seg000_tribe_nations = Module['_seg000_tribe_nations'] = wasmExports['seg000_tribe_nations'].value;
  _seg000_tribes = Module['_seg000_tribes'] = wasmExports['seg000_tribes'].value;
  _seg000_turn_attack_pending = Module['_seg000_turn_attack_pending'] = wasmExports['seg000_turn_attack_pending'].value;
  _seg000_turn_exit_flag = Module['_seg000_turn_exit_flag'] = wasmExports['seg000_turn_exit_flag'].value;
  _seg000_unit_order_badge_chars = Module['_seg000_unit_order_badge_chars'] = wasmExports['seg000_unit_order_badge_chars'].value;
  _seg000_unit_render_display_flags = Module['_seg000_unit_render_display_flags'] = wasmExports['seg000_unit_render_display_flags'].value;
  _seg000_unit_render_show_all = Module['_seg000_unit_render_show_all'] = wasmExports['seg000_unit_render_show_all'].value;
  _seg000_unit_type_info = Module['_seg000_unit_type_info'] = wasmExports['seg000_unit_type_info'].value;
  _seg000_view_nation_word = Module['_seg000_view_nation_word'] = wasmExports['seg000_view_nation_word'].value;
  _seg000_wrapped_text_prompt = Module['_seg000_wrapped_text_prompt'] = wasmExports['seg000_wrapped_text_prompt'].value;
  _seg000_zero_pad_char = Module['_seg000_zero_pad_char'] = wasmExports['seg000_zero_pad_char'].value;
  _seg000_zoom_shift = Module['_seg000_zoom_shift'] = wasmExports['seg000_zoom_shift'].value;
  _seg003_active_timer_offset = Module['_seg003_active_timer_offset'] = wasmExports['seg003_active_timer_offset'].value;
  _seg003_active_timer_segment = Module['_seg003_active_timer_segment'] = wasmExports['seg003_active_timer_segment'].value;
  _seg003_animation_tile_height = Module['_seg003_animation_tile_height'] = wasmExports['seg003_animation_tile_height'].value;
  _seg003_animation_tile_width = Module['_seg003_animation_tile_width'] = wasmExports['seg003_animation_tile_width'].value;
  _seg003_back_buffer_offset = Module['_seg003_back_buffer_offset'] = wasmExports['seg003_back_buffer_offset'].value;
  _seg003_back_buffer_segment = Module['_seg003_back_buffer_segment'] = wasmExports['seg003_back_buffer_segment'].value;
  _seg003_back_surface = Module['_seg003_back_surface'] = wasmExports['seg003_back_surface'].value;
  _seg003_crt_transfer_mode_word = Module['_seg003_crt_transfer_mode_word'] = wasmExports['seg003_crt_transfer_mode_word'].value;
  _seg003_cursor_buffer_start = Module['_seg003_cursor_buffer_start'] = wasmExports['seg003_cursor_buffer_start'].value;
  _seg003_cursor_cached_x = Module['_seg003_cursor_cached_x'] = wasmExports['seg003_cursor_cached_x'].value;
  _seg003_cursor_cached_y = Module['_seg003_cursor_cached_y'] = wasmExports['seg003_cursor_cached_y'].value;
  _seg003_cursor_custom_disabled = Module['_seg003_cursor_custom_disabled'] = wasmExports['seg003_cursor_custom_disabled'].value;
  _seg003_cursor_grid_offset_x = Module['_seg003_cursor_grid_offset_x'] = wasmExports['seg003_cursor_grid_offset_x'].value;
  _seg003_cursor_grid_offset_y = Module['_seg003_cursor_grid_offset_y'] = wasmExports['seg003_cursor_grid_offset_y'].value;
  _seg003_cursor_save_buffer_offset = Module['_seg003_cursor_save_buffer_offset'] = wasmExports['seg003_cursor_save_buffer_offset'].value;
  _seg003_cursor_save_buffer_segment = Module['_seg003_cursor_save_buffer_segment'] = wasmExports['seg003_cursor_save_buffer_segment'].value;
  _seg003_cursor_saved_dimensions = Module['_seg003_cursor_saved_dimensions'] = wasmExports['seg003_cursor_saved_dimensions'].value;
  _seg003_cursor_saved_offset = Module['_seg003_cursor_saved_offset'] = wasmExports['seg003_cursor_saved_offset'].value;
  _seg003_cursor_saved_screen_offset = Module['_seg003_cursor_saved_screen_offset'] = wasmExports['seg003_cursor_saved_screen_offset'].value;
  _seg003_cursor_saved_segment = Module['_seg003_cursor_saved_segment'] = wasmExports['seg003_cursor_saved_segment'].value;
  _seg003_cursor_saved_sprite_offset = Module['_seg003_cursor_saved_sprite_offset'] = wasmExports['seg003_cursor_saved_sprite_offset'].value;
  _seg003_cursor_saved_x = Module['_seg003_cursor_saved_x'] = wasmExports['seg003_cursor_saved_x'].value;
  _seg003_cursor_scanline_stride = Module['_seg003_cursor_scanline_stride'] = wasmExports['seg003_cursor_scanline_stride'].value;
  _seg003_cursor_shape_mask = Module['_seg003_cursor_shape_mask'] = wasmExports['seg003_cursor_shape_mask'].value;
  _seg003_cursor_skip_x = Module['_seg003_cursor_skip_x'] = wasmExports['seg003_cursor_skip_x'].value;
  _seg003_cursor_skip_y = Module['_seg003_cursor_skip_y'] = wasmExports['seg003_cursor_skip_y'].value;
  _seg003_cursor_sprite_offset = Module['_seg003_cursor_sprite_offset'] = wasmExports['seg003_cursor_sprite_offset'].value;
  _seg003_cursor_surface = Module['_seg003_cursor_surface'] = wasmExports['seg003_cursor_surface'].value;
  _seg003_cursor_visible_height = Module['_seg003_cursor_visible_height'] = wasmExports['seg003_cursor_visible_height'].value;
  _seg003_cursor_visible_width = Module['_seg003_cursor_visible_width'] = wasmExports['seg003_cursor_visible_width'].value;
  _seg003_cursor_visible_x = Module['_seg003_cursor_visible_x'] = wasmExports['seg003_cursor_visible_x'].value;
  _seg003_cursor_visible_y = Module['_seg003_cursor_visible_y'] = wasmExports['seg003_cursor_visible_y'].value;
  _seg003_custom_cursor_mode = Module['_seg003_custom_cursor_mode'] = wasmExports['seg003_custom_cursor_mode'].value;
  _seg003_dispatch_table_words = Module['_seg003_dispatch_table_words'] = wasmExports['seg003_dispatch_table_words'].value;
  _seg003_display_screen_arg0 = Module['_seg003_display_screen_arg0'] = wasmExports['seg003_display_screen_arg0'].value;
  _seg003_display_screen_arg1 = Module['_seg003_display_screen_arg1'] = wasmExports['seg003_display_screen_arg1'].value;
  _seg003_draw_origin_linear_offset = Module['_seg003_draw_origin_linear_offset'] = wasmExports['seg003_draw_origin_linear_offset'].value;
  _seg003_draw_rect_video_column = Module['_seg003_draw_rect_video_column'] = wasmExports['seg003_draw_rect_video_column'].value;
  _seg003_draw_rect_video_offset = Module['_seg003_draw_rect_video_offset'] = wasmExports['seg003_draw_rect_video_offset'].value;
  _seg003_file_extension_separator = Module['_seg003_file_extension_separator'] = wasmExports['seg003_file_extension_separator'].value;
  _seg003_font_palette = Module['_seg003_font_palette'] = wasmExports['seg003_font_palette'].value;
  _seg003_format_directory = Module['_seg003_format_directory'] = wasmExports['seg003_format_directory'].value;
  _seg003_format_locale_mode = Module['_seg003_format_locale_mode'] = wasmExports['seg003_format_locale_mode'].value;
  _seg003_front_surface = Module['_seg003_front_surface'] = wasmExports['seg003_front_surface'].value;
  _seg003_mouse_coord_x_shift = Module['_seg003_mouse_coord_x_shift'] = wasmExports['seg003_mouse_coord_x_shift'].value;
  _seg003_mouse_coord_y_shift = Module['_seg003_mouse_coord_y_shift'] = wasmExports['seg003_mouse_coord_y_shift'].value;
  _seg003_mouse_deferred_raw_x = Module['_seg003_mouse_deferred_raw_x'] = wasmExports['seg003_mouse_deferred_raw_x'].value;
  _seg003_mouse_deferred_raw_y = Module['_seg003_mouse_deferred_raw_y'] = wasmExports['seg003_mouse_deferred_raw_y'].value;
  _seg003_mouse_event_lock = Module['_seg003_mouse_event_lock'] = wasmExports['seg003_mouse_event_lock'].value;
  _seg003_mouse_init_byte_05ab = Module['_seg003_mouse_init_byte_05ab'] = wasmExports['seg003_mouse_init_byte_05ab'].value;
  _seg003_mouse_present_word = Module['_seg003_mouse_present_word'] = wasmExports['seg003_mouse_present_word'].value;
  _seg003_mouse_video_mode_word = Module['_seg003_mouse_video_mode_word'] = wasmExports['seg003_mouse_video_mode_word'].value;
  _seg003_num_active_timer_slots = Module['_seg003_num_active_timer_slots'] = wasmExports['seg003_num_active_timer_slots'].value;
  _seg003_numeric_prefix_char_class = Module['_seg003_numeric_prefix_char_class'] = wasmExports['seg003_numeric_prefix_char_class'].value;
  _seg003_palette_anim_offset = Module['_seg003_palette_anim_offset'] = wasmExports['seg003_palette_anim_offset'].value;
  _seg003_palette_anim_segment = Module['_seg003_palette_anim_segment'] = wasmExports['seg003_palette_anim_segment'].value;
  _seg003_palette_rotate_scratch = Module['_seg003_palette_rotate_scratch'] = wasmExports['seg003_palette_rotate_scratch'].value;
  _seg003_path_backslash_a = Module['_seg003_path_backslash_a'] = wasmExports['seg003_path_backslash_a'].value;
  _seg003_path_backslash_b = Module['_seg003_path_backslash_b'] = wasmExports['seg003_path_backslash_b'].value;
  _seg003_primary_clip_height = Module['_seg003_primary_clip_height'] = wasmExports['seg003_primary_clip_height'].value;
  _seg003_primary_clip_offset = Module['_seg003_primary_clip_offset'] = wasmExports['seg003_primary_clip_offset'].value;
  _seg003_primary_clip_segment = Module['_seg003_primary_clip_segment'] = wasmExports['seg003_primary_clip_segment'].value;
  _seg003_primary_clip_stride = Module['_seg003_primary_clip_stride'] = wasmExports['seg003_primary_clip_stride'].value;
  _seg003_save_filename_template = Module['_seg003_save_filename_template'] = wasmExports['seg003_save_filename_template'].value;
  _seg003_save_read_mode = Module['_seg003_save_read_mode'] = wasmExports['seg003_save_read_mode'].value;
  _seg003_save_slot_cursor = Module['_seg003_save_slot_cursor'] = wasmExports['seg003_save_slot_cursor'].value;
  _seg003_save_slot_in_use = Module['_seg003_save_slot_in_use'] = wasmExports['seg003_save_slot_in_use'].value;
  _seg003_save_write_mode = Module['_seg003_save_write_mode'] = wasmExports['seg003_save_write_mode'].value;
  _seg003_sprite_table_offset = Module['_seg003_sprite_table_offset'] = wasmExports['seg003_sprite_table_offset'].value;
  _seg003_sprite_table_segment = Module['_seg003_sprite_table_segment'] = wasmExports['seg003_sprite_table_segment'].value;
  _seg003_timer_animation_enabled = Module['_seg003_timer_animation_enabled'] = wasmExports['seg003_timer_animation_enabled'].value;
  _seg003_timer_animation_mode = Module['_seg003_timer_animation_mode'] = wasmExports['seg003_timer_animation_mode'].value;
  _seg003_timer_byte_0378 = Module['_seg003_timer_byte_0378'] = wasmExports['seg003_timer_byte_0378'].value;
  _seg003_timer_callback_enabled = Module['_seg003_timer_callback_enabled'] = wasmExports['seg003_timer_callback_enabled'].value;
  _seg003_timer_callback_offset = Module['_seg003_timer_callback_offset'] = wasmExports['seg003_timer_callback_offset'].value;
  _seg003_timer_callback_segment = Module['_seg003_timer_callback_segment'] = wasmExports['seg003_timer_callback_segment'].value;
  _seg003_timer_divider_0376 = Module['_seg003_timer_divider_0376'] = wasmExports['seg003_timer_divider_0376'].value;
  _seg003_timer_divider_0377 = Module['_seg003_timer_divider_0377'] = wasmExports['seg003_timer_divider_0377'].value;
  _seg003_timer_frame_skip_counter = Module['_seg003_timer_frame_skip_counter'] = wasmExports['seg003_timer_frame_skip_counter'].value;
  _seg003_timer_install_flag = Module['_seg003_timer_install_flag'] = wasmExports['seg003_timer_install_flag'].value;
  _seg003_timer_palette_entry_count = Module['_seg003_timer_palette_entry_count'] = wasmExports['seg003_timer_palette_entry_count'].value;
  _seg003_timer_saved_callback_sp = Module['_seg003_timer_saved_callback_sp'] = wasmExports['seg003_timer_saved_callback_sp'].value;
  _seg003_timer_saved_callback_ss = Module['_seg003_timer_saved_callback_ss'] = wasmExports['seg003_timer_saved_callback_ss'].value;
  _seg003_timer_saved_interrupt_sp = Module['_seg003_timer_saved_interrupt_sp'] = wasmExports['seg003_timer_saved_interrupt_sp'].value;
  _seg003_timer_saved_interrupt_ss = Module['_seg003_timer_saved_interrupt_ss'] = wasmExports['seg003_timer_saved_interrupt_ss'].value;
  _seg003_timer_slot_timestamps = Module['_seg003_timer_slot_timestamps'] = wasmExports['seg003_timer_slot_timestamps'].value;
  _seg003_timer_slots = Module['_seg003_timer_slots'] = wasmExports['seg003_timer_slots'].value;
  _seg003_turn_display_word = Module['_seg003_turn_display_word'] = wasmExports['seg003_turn_display_word'].value;
  _seg003_turn_viewport_cache_x = Module['_seg003_turn_viewport_cache_x'] = wasmExports['seg003_turn_viewport_cache_x'].value;
  _seg003_turn_viewport_cache_y = Module['_seg003_turn_viewport_cache_y'] = wasmExports['seg003_turn_viewport_cache_y'].value;
  _seg003_unit_info_nation_index_word = Module['_seg003_unit_info_nation_index_word'] = wasmExports['seg003_unit_info_nation_index_word'].value;
  _seg003_unit_info_nation_text_ids = Module['_seg003_unit_info_nation_text_ids'] = wasmExports['seg003_unit_info_nation_text_ids'].value;
  _seg003_unit_render_show_all = Module['_seg003_unit_render_show_all'] = wasmExports['seg003_unit_render_show_all'].value;
  _seg003_unit_render_view_nation = Module['_seg003_unit_render_view_nation'] = wasmExports['seg003_unit_render_view_nation'].value;
  _seg003_unit_type_name_table = Module['_seg003_unit_type_name_table'] = wasmExports['seg003_unit_type_name_table'].value;
  _seg003_vga_palette_burst_limit = Module['_seg003_vga_palette_burst_limit'] = wasmExports['seg003_vga_palette_burst_limit'].value;
  _seg003_viewport_cursor_game_mode = Module['_seg003_viewport_cursor_game_mode'] = wasmExports['seg003_viewport_cursor_game_mode'].value;
  _seg003_viewport_cursor_visibility = Module['_seg003_viewport_cursor_visibility'] = wasmExports['seg003_viewport_cursor_visibility'].value;
  _seg003_viewport_cursor_zoom = Module['_seg003_viewport_cursor_zoom'] = wasmExports['seg003_viewport_cursor_zoom'].value;
  _seg004_c_file_info_prefix = Module['_seg004_c_file_info_prefix'] = wasmExports['seg004_c_file_info_prefix'].value;
  _seg004_ctrl_break_irq = Module['_seg004_ctrl_break_irq'] = wasmExports['seg004_ctrl_break_irq'].value;
  _seg004_ctrl_break_saved = Module['_seg004_ctrl_break_saved'] = wasmExports['seg004_ctrl_break_saved'].value;
  _seg004_device_name_table = Module['_seg004_device_name_table'] = wasmExports['seg004_device_name_table'].value;
  _seg004_dos_errno_map = Module['_seg004_dos_errno_map'] = wasmExports['seg004_dos_errno_map'].value;
  _seg004_ds_memory = Module['_seg004_ds_memory'] = wasmExports['seg004_ds_memory'].value;
  _seg004_near_heap = Module['_seg004_near_heap'] = wasmExports['seg004_near_heap'].value;
  _seg004_null_string = Module['_seg004_null_string'] = wasmExports['seg004_null_string'].value;
  _seg004_null_string_len = Module['_seg004_null_string_len'] = wasmExports['seg004_null_string_len'].value;
  _seg004_printf_state_table = Module['_seg004_printf_state_table'] = wasmExports['seg004_printf_state_table'].value;
  _seg004_tmp_dir_prefix = Module['_seg004_tmp_dir_prefix'] = wasmExports['seg004_tmp_dir_prefix'].value;
  _seg004_tmp_separator = Module['_seg004_tmp_separator'] = wasmExports['seg004_tmp_separator'].value;
  _seg005_atexit_table = Module['_seg005_atexit_table'] = wasmExports['seg005_atexit_table'].value;
  _seg005_audio_device_table = Module['_seg005_audio_device_table'] = wasmExports['seg005_audio_device_table'].value;
  _seg005_audio_read_remaining = Module['_seg005_audio_read_remaining'] = wasmExports['seg005_audio_read_remaining'].value;
  _seg005_audio_read_total = Module['_seg005_audio_read_total'] = wasmExports['seg005_audio_read_total'].value;
  _seg005_audio_write_remaining = Module['_seg005_audio_write_remaining'] = wasmExports['seg005_audio_write_remaining'].value;
  _seg005_audio_written = Module['_seg005_audio_written'] = wasmExports['seg005_audio_written'].value;
  _seg005_cmd_switch_prefix = Module['_seg005_cmd_switch_prefix'] = wasmExports['seg005_cmd_switch_prefix'].value;
  _seg005_comspec_env_name = Module['_seg005_comspec_env_name'] = wasmExports['seg005_comspec_env_name'].value;
  _seg005_crt_dos_errno = Module['_seg005_crt_dos_errno'] = wasmExports['seg005_crt_dos_errno'].value;
  _seg005_crt_dos_handle_limit = Module['_seg005_crt_dos_handle_limit'] = wasmExports['seg005_crt_dos_handle_limit'].value;
  _seg005_crt_env_file_info_prefix = Module['_seg005_crt_env_file_info_prefix'] = wasmExports['seg005_crt_env_file_info_prefix'].value;
  _seg005_crt_errno = Module['_seg005_crt_errno'] = wasmExports['seg005_crt_errno'].value;
  _seg005_crt_fmode_flags = Module['_seg005_crt_fmode_flags'] = wasmExports['seg005_crt_fmode_flags'].value;
  _seg005_crt_handle_flags = Module['_seg005_crt_handle_flags'] = wasmExports['seg005_crt_handle_flags'].value;
  _seg005_crt_inherit_handles = Module['_seg005_crt_inherit_handles'] = wasmExports['seg005_crt_inherit_handles'].value;
  _seg005_crt_psp_segment = Module['_seg005_crt_psp_segment'] = wasmExports['seg005_crt_psp_segment'].value;
  _seg005_crt_stack_limit = Module['_seg005_crt_stack_limit'] = wasmExports['seg005_crt_stack_limit'].value;
  _seg005_crt_umask = Module['_seg005_crt_umask'] = wasmExports['seg005_crt_umask'].value;
  _seg005_ctrlc_vector_off = Module['_seg005_ctrlc_vector_off'] = wasmExports['seg005_ctrlc_vector_off'].value;
  _seg005_ctrlc_vector_seg = Module['_seg005_ctrlc_vector_seg'] = wasmExports['seg005_ctrlc_vector_seg'].value;
  _seg005_dos_version_major = Module['_seg005_dos_version_major'] = wasmExports['seg005_dos_version_major'].value;
  _seg005_dos_version_minor = Module['_seg005_dos_version_minor'] = wasmExports['seg005_dos_version_minor'].value;
  _seg005_driver_vector_table = Module['_seg005_driver_vector_table'] = wasmExports['seg005_driver_vector_table'].value;
  _seg005_exec_child_segment = Module['_seg005_exec_child_segment'] = wasmExports['seg005_exec_child_segment'].value;
  _seg005_exec_env_size = Module['_seg005_exec_env_size'] = wasmExports['seg005_exec_env_size'].value;
  _seg005_exec_saved_mcb = Module['_seg005_exec_saved_mcb'] = wasmExports['seg005_exec_saved_mcb'].value;
  _seg005_file_extensions = Module['_seg005_file_extensions'] = wasmExports['seg005_file_extensions'].value;
  _seg005_heap_min_block_size = Module['_seg005_heap_min_block_size'] = wasmExports['seg005_heap_min_block_size'].value;
  _seg005_overlay_exec_load_seg = Module['_seg005_overlay_exec_load_seg'] = wasmExports['seg005_overlay_exec_load_seg'].value;
  _seg005_overlay_exec_reloc_seg = Module['_seg005_overlay_exec_reloc_seg'] = wasmExports['seg005_overlay_exec_reloc_seg'].value;
  _seg005_overlay_mcb_owner = Module['_seg005_overlay_mcb_owner'] = wasmExports['seg005_overlay_mcb_owner'].value;
  _seg005_path_env_name = Module['_seg005_path_env_name'] = wasmExports['seg005_path_env_name'].value;
  _seg005_path_separator = Module['_seg005_path_separator'] = wasmExports['seg005_path_separator'].value;
  _seg005_sound_music_entry_seg = Module['_seg005_sound_music_entry_seg'] = wasmExports['seg005_sound_music_entry_seg'].value;
  _seg005_sound_sfx_entry_seg = Module['_seg005_sound_sfx_entry_seg'] = wasmExports['seg005_sound_sfx_entry_seg'].value;
  _seg005_sound_status_entry_seg = Module['_seg005_sound_status_entry_seg'] = wasmExports['seg005_sound_status_entry_seg'].value;
  _seg005_xms_available = Module['_seg005_xms_available'] = wasmExports['seg005_xms_available'].value;
  _seg005_xms_entry_offset = Module['_seg005_xms_entry_offset'] = wasmExports['seg005_xms_entry_offset'].value;
  _seg005_xms_entry_segment = Module['_seg005_xms_entry_segment'] = wasmExports['seg005_xms_entry_segment'].value;
  _seg005_xms_handle_count = Module['_seg005_xms_handle_count'] = wasmExports['seg005_xms_handle_count'].value;
  _seg005_xms_handle_table = Module['_seg005_xms_handle_table'] = wasmExports['seg005_xms_handle_table'].value;
  _seg005_xms_init_done = Module['_seg005_xms_init_done'] = wasmExports['seg005_xms_init_done'].value;
  _seg005_xms_slot_a = Module['_seg005_xms_slot_a'] = wasmExports['seg005_xms_slot_a'].value;
  _seg005_xms_slot_b = Module['_seg005_xms_slot_b'] = wasmExports['seg005_xms_slot_b'].value;
  _seg005_xms_slot_mode = Module['_seg005_xms_slot_mode'] = wasmExports['seg005_xms_slot_mode'].value;
  _seg005_xms_umb_base = Module['_seg005_xms_umb_base'] = wasmExports['seg005_xms_umb_base'].value;
  _seg005_xms_version = Module['_seg005_xms_version'] = wasmExports['seg005_xms_version'].value;
  _selected_colony_offset = Module['_selected_colony_offset'] = wasmExports['selected_colony_offset'].value;
  _session_active = Module['_session_active'] = wasmExports['session_active'].value;
  _session_flags = Module['_session_flags'] = wasmExports['session_flags'].value;
  _signed_lookup_02ca = Module['_signed_lookup_02ca'] = wasmExports['signed_lookup_02ca'].value;
  _skip_intro_video = Module['_skip_intro_video'] = wasmExports['skip_intro_video'].value;
  _sound_channel_mask = Module['_sound_channel_mask'] = wasmExports['sound_channel_mask'].value;
  _sound_driver_active = Module['_sound_driver_active'] = wasmExports['sound_driver_active'].value;
  _sound_effect_id = Module['_sound_effect_id'] = wasmExports['sound_effect_id'].value;
  _sound_effect_timer = Module['_sound_effect_timer'] = wasmExports['sound_effect_timer'].value;
  _sound_mode = Module['_sound_mode'] = wasmExports['sound_mode'].value;
  _sound_music_entry_offset = Module['_sound_music_entry_offset'] = wasmExports['sound_music_entry_offset'].value;
  _sound_playing = Module['_sound_playing'] = wasmExports['sound_playing'].value;
  _sound_sfx_entry_offset = Module['_sound_sfx_entry_offset'] = wasmExports['sound_sfx_entry_offset'].value;
  _sound_status_entry_offset = Module['_sound_status_entry_offset'] = wasmExports['sound_status_entry_offset'].value;
  _sound_tick_flag = Module['_sound_tick_flag'] = wasmExports['sound_tick_flag'].value;
  _spain_bonus_label = Module['_spain_bonus_label'] = wasmExports['spain_bonus_label'].value;
  _sprite_data_offset = Module['_sprite_data_offset'] = wasmExports['sprite_data_offset'].value;
  _sprite_data_segment = Module['_sprite_data_segment'] = wasmExports['sprite_data_segment'].value;
  _sprite_offset_x = Module['_sprite_offset_x'] = wasmExports['sprite_offset_x'].value;
  _sprite_offset_y = Module['_sprite_offset_y'] = wasmExports['sprite_offset_y'].value;
  _sprite_sheet_offset = Module['_sprite_sheet_offset'] = wasmExports['sprite_sheet_offset'].value;
  _sprite_sheet_segment = Module['_sprite_sheet_segment'] = wasmExports['sprite_sheet_segment'].value;
  _sprite_x_low_byte = Module['_sprite_x_low_byte'] = wasmExports['sprite_x_low_byte'].value;
  _startup_america_234f = Module['_startup_america_234f'] = wasmExports['startup_america_234f'].value;
  _startup_artillery_count_total_word = Module['_startup_artillery_count_total_word'] = wasmExports['startup_artillery_count_total_word'].value;
  _startup_autoplay_flag_byte = Module['_startup_autoplay_flag_byte'] = wasmExports['startup_autoplay_flag_byte'].value;
  _startup_backbuffer_offset_word = Module['_startup_backbuffer_offset_word'] = wasmExports['startup_backbuffer_offset_word'].value;
  _startup_backbuffer_segment_word = Module['_startup_backbuffer_segment_word'] = wasmExports['startup_backbuffer_segment_word'].value;
  _startup_beginmenu_2345 = Module['_startup_beginmenu_2345'] = wasmExports['startup_beginmenu_2345'].value;
  _startup_colony_flag_state_word = Module['_startup_colony_flag_state_word'] = wasmExports['startup_colony_flag_state_word'].value;
  _startup_colony_prefix = Module['_startup_colony_prefix'] = wasmExports['startup_colony_prefix'].value;
  _startup_country_names_table = Module['_startup_country_names_table'] = wasmExports['startup_country_names_table'].value;
  _startup_cursor_key = Module['_startup_cursor_key'] = wasmExports['startup_cursor_key'].value;
  _startup_cursor_segment = Module['_startup_cursor_segment'] = wasmExports['startup_cursor_segment'].value;
  _startup_dialog_default_accent_byte = Module['_startup_dialog_default_accent_byte'] = wasmExports['startup_dialog_default_accent_byte'].value;
  _startup_dialog_default_background_byte = Module['_startup_dialog_default_background_byte'] = wasmExports['startup_dialog_default_background_byte'].value;
  _startup_dialog_default_border_byte = Module['_startup_dialog_default_border_byte'] = wasmExports['startup_dialog_default_border_byte'].value;
  _startup_dialog_default_bottom_byte = Module['_startup_dialog_default_bottom_byte'] = wasmExports['startup_dialog_default_bottom_byte'].value;
  _startup_dialog_default_left_byte = Module['_startup_dialog_default_left_byte'] = wasmExports['startup_dialog_default_left_byte'].value;
  _startup_dialog_default_primary_byte = Module['_startup_dialog_default_primary_byte'] = wasmExports['startup_dialog_default_primary_byte'].value;
  _startup_dialog_default_right_byte = Module['_startup_dialog_default_right_byte'] = wasmExports['startup_dialog_default_right_byte'].value;
  _startup_dialog_default_width_byte = Module['_startup_dialog_default_width_byte'] = wasmExports['startup_dialog_default_width_byte'].value;
  _startup_display_ptr_hi_word = Module['_startup_display_ptr_hi_word'] = wasmExports['startup_display_ptr_hi_word'].value;
  _startup_display_ptr_lo_word = Module['_startup_display_ptr_lo_word'] = wasmExports['startup_display_ptr_lo_word'].value;
  _startup_ds_0104_word = Module['_startup_ds_0104_word'] = wasmExports['startup_ds_0104_word'].value;
  _startup_ds_018c_word = Module['_startup_ds_018c_word'] = wasmExports['startup_ds_018c_word'].value;
  _startup_ds_082e_word = Module['_startup_ds_082e_word'] = wasmExports['startup_ds_082e_word'].value;
  _startup_ds_083a_word = Module['_startup_ds_083a_word'] = wasmExports['startup_ds_083a_word'].value;
  _startup_ds_14a4_word = Module['_startup_ds_14a4_word'] = wasmExports['startup_ds_14a4_word'].value;
  _startup_ds_14a8_word = Module['_startup_ds_14a8_word'] = wasmExports['startup_ds_14a8_word'].value;
  _startup_ds_14ae_word = Module['_startup_ds_14ae_word'] = wasmExports['startup_ds_14ae_word'].value;
  _startup_ds_14b0_word = Module['_startup_ds_14b0_word'] = wasmExports['startup_ds_14b0_word'].value;
  _startup_ds_14b2_word = Module['_startup_ds_14b2_word'] = wasmExports['startup_ds_14b2_word'].value;
  _startup_ds_14b4_word = Module['_startup_ds_14b4_word'] = wasmExports['startup_ds_14b4_word'].value;
  _startup_ds_14b6_word = Module['_startup_ds_14b6_word'] = wasmExports['startup_ds_14b6_word'].value;
  _startup_ds_14b8_word = Module['_startup_ds_14b8_word'] = wasmExports['startup_ds_14b8_word'].value;
  _startup_ds_14ba_word = Module['_startup_ds_14ba_word'] = wasmExports['startup_ds_14ba_word'].value;
  _startup_ds_1f56_byte = Module['_startup_ds_1f56_byte'] = wasmExports['startup_ds_1f56_byte'].value;
  _startup_ds_1f9e_word = Module['_startup_ds_1f9e_word'] = wasmExports['startup_ds_1f9e_word'].value;
  _startup_ds_1fa0_word = Module['_startup_ds_1fa0_word'] = wasmExports['startup_ds_1fa0_word'].value;
  _startup_ds_260a_word = Module['_startup_ds_260a_word'] = wasmExports['startup_ds_260a_word'].value;
  _startup_ds_53de_word = Module['_startup_ds_53de_word'] = wasmExports['startup_ds_53de_word'].value;
  _startup_ds_8334_word = Module['_startup_ds_8334_word'] = wasmExports['startup_ds_8334_word'].value;
  _startup_ds_8336_word = Module['_startup_ds_8336_word'] = wasmExports['startup_ds_8336_word'].value;
  _startup_ds_83a8_word = Module['_startup_ds_83a8_word'] = wasmExports['startup_ds_83a8_word'].value;
  _startup_ds_8d80_word = Module['_startup_ds_8d80_word'] = wasmExports['startup_ds_8d80_word'].value;
  _startup_ds_917a_word = Module['_startup_ds_917a_word'] = wasmExports['startup_ds_917a_word'].value;
  _startup_ds_9400_word = Module['_startup_ds_9400_word'] = wasmExports['startup_ds_9400_word'].value;
  _startup_ds_9402_word = Module['_startup_ds_9402_word'] = wasmExports['startup_ds_9402_word'].value;
  _startup_ds_9404_word = Module['_startup_ds_9404_word'] = wasmExports['startup_ds_9404_word'].value;
  _startup_ds_9406_word = Module['_startup_ds_9406_word'] = wasmExports['startup_ds_9406_word'].value;
  _startup_empty_slot_label = Module['_startup_empty_slot_label'] = wasmExports['startup_empty_slot_label'].value;
  _startup_end_turn_flag_byte = Module['_startup_end_turn_flag_byte'] = wasmExports['startup_end_turn_flag_byte'].value;
  _startup_error_code = Module['_startup_error_code'] = wasmExports['startup_error_code'].value;
  _startup_european_power_count_byte = Module['_startup_european_power_count_byte'] = wasmExports['startup_european_power_count_byte'].value;
  _startup_expedition_man_o_war_word = Module['_startup_expedition_man_o_war_word'] = wasmExports['startup_expedition_man_o_war_word'].value;
  _startup_expeditionary_force_2_table = Module['_startup_expeditionary_force_2_table'] = wasmExports['startup_expeditionary_force_2_table'].value;
  _startup_expeditionary_force_table = Module['_startup_expeditionary_force_table'] = wasmExports['startup_expeditionary_force_table'].value;
  _startup_font_intro = Module['_startup_font_intro'] = wasmExports['startup_font_intro'].value;
  _startup_font_tiny = Module['_startup_font_tiny'] = wasmExports['startup_font_tiny'].value;
  _startup_forced_view_nation_word = Module['_startup_forced_view_nation_word'] = wasmExports['startup_forced_view_nation_word'].value;
  _startup_forested_21bf = Module['_startup_forested_21bf'] = wasmExports['startup_forested_21bf'].value;
  _startup_game_section = Module['_startup_game_section'] = wasmExports['startup_game_section'].value;
  _startup_gfx_rect_a = Module['_startup_gfx_rect_a'] = wasmExports['startup_gfx_rect_a'].value;
  _startup_gfx_rect_a_flags_word = Module['_startup_gfx_rect_a_flags_word'] = wasmExports['startup_gfx_rect_a_flags_word'].value;
  _startup_gfx_rect_a_ptr_word = Module['_startup_gfx_rect_a_ptr_word'] = wasmExports['startup_gfx_rect_a_ptr_word'].value;
  _startup_gfx_rect_b = Module['_startup_gfx_rect_b'] = wasmExports['startup_gfx_rect_b'].value;
  _startup_gfx_state_ptrs_word = Module['_startup_gfx_state_ptrs_word'] = wasmExports['startup_gfx_state_ptrs_word'].value;
  _startup_head_flags_hi_byte = Module['_startup_head_flags_hi_byte'] = wasmExports['startup_head_flags_hi_byte'].value;
  _startup_head_flags_lo_word = Module['_startup_head_flags_lo_word'] = wasmExports['startup_head_flags_lo_word'].value;
  _startup_head_save_slot_word = Module['_startup_head_save_slot_word'] = wasmExports['startup_head_save_slot_word'].value;
  _startup_indian_nation_count_byte = Module['_startup_indian_nation_count_byte'] = wasmExports['startup_indian_nation_count_byte'].value;
  _startup_key_actions = Module['_startup_key_actions'] = wasmExports['startup_key_actions'].value;
  _startup_key_amer2_mp = Module['_startup_key_amer2_mp'] = wasmExports['startup_key_amer2_mp'].value;
  _startup_key_attitude = Module['_startup_key_attitude'] = wasmExports['startup_key_attitude'].value;
  _startup_key_attitudinal = Module['_startup_key_attitudinal'] = wasmExports['startup_key_attitudinal'].value;
  _startup_key_building = Module['_startup_key_building'] = wasmExports['startup_key_building'].value;
  _startup_key_cargo = Module['_startup_key_cargo'] = wasmExports['startup_key_cargo'].value;
  _startup_key_cheat = Module['_startup_key_cheat'] = wasmExports['startup_key_cheat'].value;
  _startup_key_class = Module['_startup_key_class'] = wasmExports['startup_key_class'].value;
  _startup_key_cmessage = Module['_startup_key_cmessage'] = wasmExports['startup_key_cmessage'].value;
  _startup_key_cmisc = Module['_startup_key_cmisc'] = wasmExports['startup_key_cmisc'].value;
  _startup_key_colonyname = Module['_startup_key_colonyname'] = wasmExports['startup_key_colonyname'].value;
  _startup_key_colors = Module['_startup_key_colors'] = wasmExports['startup_key_colors'].value;
  _startup_key_country = Module['_startup_key_country'] = wasmExports['startup_key_country'].value;
  _startup_key_ctitle = Module['_startup_key_ctitle'] = wasmExports['startup_key_ctitle'].value;
  _startup_key_difficulty = Module['_startup_key_difficulty'] = wasmExports['startup_key_difficulty'].value;
  _startup_key_eurolabel = Module['_startup_key_eurolabel'] = wasmExports['startup_key_eurolabel'].value;
  _startup_key_fathers = Module['_startup_key_fathers'] = wasmExports['startup_key_fathers'].value;
  _startup_key_founding = Module['_startup_key_founding'] = wasmExports['startup_key_founding'].value;
  _startup_key_game = Module['_startup_key_game'] = wasmExports['startup_key_game'].value;
  _startup_key_homeport = Module['_startup_key_homeport'] = wasmExports['startup_key_homeport'].value;
  _startup_key_info = Module['_startup_key_info'] = wasmExports['startup_key_info'].value;
  _startup_key_kinglss = Module['_startup_key_kinglss'] = wasmExports['startup_key_kinglss'].value;
  _startup_key_labels = Module['_startup_key_labels'] = wasmExports['startup_key_labels'].value;
  _startup_key_leadername_2218 = Module['_startup_key_leadername_2218'] = wasmExports['startup_key_leadername_2218'].value;
  _startup_key_levels = Module['_startup_key_levels'] = wasmExports['startup_key_levels'].value;
  _startup_key_menu = Module['_startup_key_menu'] = wasmExports['startup_key_menu'].value;
  _startup_key_misc = Module['_startup_key_misc'] = wasmExports['startup_key_misc'].value;
  _startup_key_miscellaneous = Module['_startup_key_miscellaneous'] = wasmExports['startup_key_miscellaneous'].value;
  _startup_key_mission = Module['_startup_key_mission'] = wasmExports['startup_key_mission'].value;
  _startup_key_names = Module['_startup_key_names'] = wasmExports['startup_key_names'].value;
  _startup_key_nationabbrev = Module['_startup_key_nationabbrev'] = wasmExports['startup_key_nationabbrev'].value;
  _startup_key_nationality = Module['_startup_key_nationality'] = wasmExports['startup_key_nationality'].value;
  _startup_key_orders_20af = Module['_startup_key_orders_20af'] = wasmExports['startup_key_orders_20af'].value;
  _startup_key_orders_225d = Module['_startup_key_orders_225d'] = wasmExports['startup_key_orders_225d'].value;
  _startup_key_other_names = Module['_startup_key_other_names'] = wasmExports['startup_key_other_names'].value;
  _startup_key_pedia_20d3 = Module['_startup_key_pedia_20d3'] = wasmExports['startup_key_pedia_20d3'].value;
  _startup_key_pedia_22ec = Module['_startup_key_pedia_22ec'] = wasmExports['startup_key_pedia_22ec'].value;
  _startup_key_professions = Module['_startup_key_professions'] = wasmExports['startup_key_professions'].value;
  _startup_key_reports = Module['_startup_key_reports'] = wasmExports['startup_key_reports'].value;
  _startup_key_resource = Module['_startup_key_resource'] = wasmExports['startup_key_resource'].value;
  _startup_key_route = Module['_startup_key_route'] = wasmExports['startup_key_route'].value;
  _startup_key_scenario = Module['_startup_key_scenario'] = wasmExports['startup_key_scenario'].value;
  _startup_key_seasons = Module['_startup_key_seasons'] = wasmExports['startup_key_seasons'].value;
  _startup_key_trade = Module['_startup_key_trade'] = wasmExports['startup_key_trade'].value;
  _startup_key_tribes = Module['_startup_key_tribes'] = wasmExports['startup_key_tribes'].value;
  _startup_key_unforested = Module['_startup_key_unforested'] = wasmExports['startup_key_unforested'].value;
  _startup_key_unit = Module['_startup_key_unit'] = wasmExports['startup_key_unit'].value;
  _startup_key_values = Module['_startup_key_values'] = wasmExports['startup_key_values'].value;
  _startup_key_viceroy = Module['_startup_key_viceroy'] = wasmExports['startup_key_viceroy'].value;
  _startup_key_view = Module['_startup_key_view'] = wasmExports['startup_key_view'].value;
  _startup_last_colony_viewed_word = Module['_startup_last_colony_viewed_word'] = wasmExports['startup_last_colony_viewed_word'].value;
  _startup_last_tribe_viewed_word = Module['_startup_last_tribe_viewed_word'] = wasmExports['startup_last_tribe_viewed_word'].value;
  _startup_last_unit_viewed_word = Module['_startup_last_unit_viewed_word'] = wasmExports['startup_last_unit_viewed_word'].value;
  _startup_loadgame_key = Module['_startup_loadgame_key'] = wasmExports['startup_loadgame_key'].value;
  _startup_map_cursor_layer_word = Module['_startup_map_cursor_layer_word'] = wasmExports['startup_map_cursor_layer_word'].value;
  _startup_map_cursor_offset_word = Module['_startup_map_cursor_offset_word'] = wasmExports['startup_map_cursor_offset_word'].value;
  _startup_map_filename_8554 = Module['_startup_map_filename_8554'] = wasmExports['startup_map_filename_8554'].value;
  _startup_map_fourth_layer_offset = Module['_startup_map_fourth_layer_offset'] = wasmExports['startup_map_fourth_layer_offset'].value;
  _startup_map_fourth_layer_segment = Module['_startup_map_fourth_layer_segment'] = wasmExports['startup_map_fourth_layer_segment'].value;
  _startup_map_overlay_count_buffer = Module['_startup_map_overlay_count_buffer'] = wasmExports['startup_map_overlay_count_buffer'].value;
  _startup_map_scroll_cols_word = Module['_startup_map_scroll_cols_word'] = wasmExports['startup_map_scroll_cols_word'].value;
  _startup_map_scroll_rows_word = Module['_startup_map_scroll_rows_word'] = wasmExports['startup_map_scroll_rows_word'].value;
  _startup_map_surface_offset = Module['_startup_map_surface_offset'] = wasmExports['startup_map_surface_offset'].value;
  _startup_map_surface_rows = Module['_startup_map_surface_rows'] = wasmExports['startup_map_surface_rows'].value;
  _startup_map_surface_segment = Module['_startup_map_surface_segment'] = wasmExports['startup_map_surface_segment'].value;
  _startup_map_surface_stride = Module['_startup_map_surface_stride'] = wasmExports['startup_map_surface_stride'].value;
  _startup_nation_relations_table = Module['_startup_nation_relations_table'] = wasmExports['startup_nation_relations_table'].value;
  _startup_opentile_key = Module['_startup_opentile_key'] = wasmExports['startup_opentile_key'].value;
  _startup_other_21c8 = Module['_startup_other_21c8'] = wasmExports['startup_other_21c8'].value;
  _startup_other_terrain_names_table = Module['_startup_other_terrain_names_table'] = wasmExports['startup_other_terrain_names_table'].value;
  _startup_palette_key = Module['_startup_palette_key'] = wasmExports['startup_palette_key'].value;
  _startup_parch_key = Module['_startup_parch_key'] = wasmExports['startup_parch_key'].value;
  _startup_price_accumulators_table = Module['_startup_price_accumulators_table'] = wasmExports['startup_price_accumulators_table'].value;
  _startup_resource_counter_c_word = Module['_startup_resource_counter_c_word'] = wasmExports['startup_resource_counter_c_word'].value;
  _startup_resource_names_table = Module['_startup_resource_names_table'] = wasmExports['startup_resource_names_table'].value;
  _startup_save_extension = Module['_startup_save_extension'] = wasmExports['startup_save_extension'].value;
  _startup_save_signature_text = Module['_startup_save_signature_text'] = wasmExports['startup_save_signature_text'].value;
  _startup_savegame_key = Module['_startup_savegame_key'] = wasmExports['startup_savegame_key'].value;
  _startup_season_names_table = Module['_startup_season_names_table'] = wasmExports['startup_season_names_table'].value;
  _startup_show_all_nations_word = Module['_startup_show_all_nations_word'] = wasmExports['startup_show_all_nations_word'].value;
  _startup_sound_key = Module['_startup_sound_key'] = wasmExports['startup_sound_key'].value;
  _startup_sound_mode = Module['_startup_sound_mode'] = wasmExports['startup_sound_mode'].value;
  _startup_sound_options_byte = Module['_startup_sound_options_byte'] = wasmExports['startup_sound_options_byte'].value;
  _startup_sound_options_word = Module['_startup_sound_options_word'] = wasmExports['startup_sound_options_word'].value;
  _startup_sound_word_260c = Module['_startup_sound_word_260c'] = wasmExports['startup_sound_word_260c'].value;
  _startup_sound_word_260e = Module['_startup_sound_word_260e'] = wasmExports['startup_sound_word_260e'].value;
  _startup_sound_word_2610 = Module['_startup_sound_word_2610'] = wasmExports['startup_sound_word_2610'].value;
  _startup_sound_word_2612 = Module['_startup_sound_word_2612'] = wasmExports['startup_sound_word_2612'].value;
  _startup_sound_word_2614 = Module['_startup_sound_word_2614'] = wasmExports['startup_sound_word_2614'].value;
  _startup_sound_word_2616 = Module['_startup_sound_word_2616'] = wasmExports['startup_sound_word_2616'].value;
  _startup_surface_8330 = Module['_startup_surface_8330'] = wasmExports['startup_surface_8330'].value;
  _startup_table_2f7a_byte = Module['_startup_table_2f7a_byte'] = wasmExports['startup_table_2f7a_byte'].value;
  _startup_table_5232_byte = Module['_startup_table_5232_byte'] = wasmExports['startup_table_5232_byte'].value;
  _startup_table_5238_byte = Module['_startup_table_5238_byte'] = wasmExports['startup_table_5238_byte'].value;
  _startup_table_523b_byte = Module['_startup_table_523b_byte'] = wasmExports['startup_table_523b_byte'].value;
  _startup_table_523c_byte = Module['_startup_table_523c_byte'] = wasmExports['startup_table_523c_byte'].value;
  _startup_table_523d_byte = Module['_startup_table_523d_byte'] = wasmExports['startup_table_523d_byte'].value;
  _startup_table_883a_byte = Module['_startup_table_883a_byte'] = wasmExports['startup_table_883a_byte'].value;
  _startup_table_883b_byte = Module['_startup_table_883b_byte'] = wasmExports['startup_table_883b_byte'].value;
  _startup_table_883c_byte = Module['_startup_table_883c_byte'] = wasmExports['startup_table_883c_byte'].value;
  _startup_table_8f87_byte = Module['_startup_table_8f87_byte'] = wasmExports['startup_table_8f87_byte'].value;
  _startup_table_8f8b_byte = Module['_startup_table_8f8b_byte'] = wasmExports['startup_table_8f8b_byte'].value;
  _startup_table_9654_byte = Module['_startup_table_9654_byte'] = wasmExports['startup_table_9654_byte'].value;
  _startup_table_9655_byte = Module['_startup_table_9655_byte'] = wasmExports['startup_table_9655_byte'].value;
  _startup_table_9656_byte = Module['_startup_table_9656_byte'] = wasmExports['startup_table_9656_byte'].value;
  _startup_table_9657_byte = Module['_startup_table_9657_byte'] = wasmExports['startup_table_9657_byte'].value;
  _startup_table_96fc_byte = Module['_startup_table_96fc_byte'] = wasmExports['startup_table_96fc_byte'].value;
  _startup_table_96fd_byte = Module['_startup_table_96fd_byte'] = wasmExports['startup_table_96fd_byte'].value;
  _startup_table_96fe_byte = Module['_startup_table_96fe_byte'] = wasmExports['startup_table_96fe_byte'].value;
  _startup_table_96ff_byte = Module['_startup_table_96ff_byte'] = wasmExports['startup_table_96ff_byte'].value;
  _startup_table_9700_byte = Module['_startup_table_9700_byte'] = wasmExports['startup_table_9700_byte'].value;
  _startup_table_9701_byte = Module['_startup_table_9701_byte'] = wasmExports['startup_table_9701_byte'].value;
  _startup_table_9702_byte = Module['_startup_table_9702_byte'] = wasmExports['startup_table_9702_byte'].value;
  _startup_table_9703_byte = Module['_startup_table_9703_byte'] = wasmExports['startup_table_9703_byte'].value;
  _startup_table_9704_byte = Module['_startup_table_9704_byte'] = wasmExports['startup_table_9704_byte'].value;
  _startup_terrain_key = Module['_startup_terrain_key'] = wasmExports['startup_terrain_key'].value;
  _startup_timer_high = Module['_startup_timer_high'] = wasmExports['startup_timer_high'].value;
  _startup_visible_cols_buffer = Module['_startup_visible_cols_buffer'] = wasmExports['startup_visible_cols_buffer'].value;
  _startup_visible_rows_buffer = Module['_startup_visible_rows_buffer'] = wasmExports['startup_visible_rows_buffer'].value;
  _startup_woodtile_key = Module['_startup_woodtile_key'] = wasmExports['startup_woodtile_key'].value;
  _startup_word_table_1e7e = Module['_startup_word_table_1e7e'] = wasmExports['startup_word_table_1e7e'].value;
  _status_message_index = Module['_status_message_index'] = wasmExports['status_message_index'].value;
  _system_allocation_name = Module['_system_allocation_name'] = wasmExports['system_allocation_name'].value;
  _terrain_cost_by_offset = Module['_terrain_cost_by_offset'] = wasmExports['terrain_cost_by_offset'].value;
  _terrain_cursor_offset = Module['_terrain_cursor_offset'] = wasmExports['terrain_cursor_offset'].value;
  _terrain_cursor_segment = Module['_terrain_cursor_segment'] = wasmExports['terrain_cursor_segment'].value;
  _terrain_defense_at_offset = Module['_terrain_defense_at_offset'] = wasmExports['terrain_defense_at_offset'].value;
  _terrain_display_mode = Module['_terrain_display_mode'] = wasmExports['terrain_display_mode'].value;
  _terrain_has_yield_by_offset = Module['_terrain_has_yield_by_offset'] = wasmExports['terrain_has_yield_by_offset'].value;
  _terrain_label = Module['_terrain_label'] = wasmExports['terrain_label'].value;
  _terrain_layer_offset = Module['_terrain_layer_offset'] = wasmExports['terrain_layer_offset'].value;
  _terrain_layer_segment = Module['_terrain_layer_segment'] = wasmExports['terrain_layer_segment'].value;
  _terrain_movement_at_offset = Module['_terrain_movement_at_offset'] = wasmExports['terrain_movement_at_offset'].value;
  _terrain_name_at_offset = Module['_terrain_name_at_offset'] = wasmExports['terrain_name_at_offset'].value;
  _terrain_resource_table = Module['_terrain_resource_table'] = wasmExports['terrain_resource_table'].value;
  _terrain_rule_04_at_offset = Module['_terrain_rule_04_at_offset'] = wasmExports['terrain_rule_04_at_offset'].value;
  _terrain_rule_05_at_offset = Module['_terrain_rule_05_at_offset'] = wasmExports['terrain_rule_05_at_offset'].value;
  _terrain_source_height = Module['_terrain_source_height'] = wasmExports['terrain_source_height'].value;
  _terrain_source_offset = Module['_terrain_source_offset'] = wasmExports['terrain_source_offset'].value;
  _terrain_source_segment = Module['_terrain_source_segment'] = wasmExports['terrain_source_segment'].value;
  _terrain_source_stride = Module['_terrain_source_stride'] = wasmExports['terrain_source_stride'].value;
  _terrain_sprite_sheet_offset = Module['_terrain_sprite_sheet_offset'] = wasmExports['terrain_sprite_sheet_offset'].value;
  _terrain_sprite_sheet_segment = Module['_terrain_sprite_sheet_segment'] = wasmExports['terrain_sprite_sheet_segment'].value;
  _tile_bonus_cache = Module['_tile_bonus_cache'] = wasmExports['tile_bonus_cache'].value;
  _tile_bonus_cache_valid = Module['_tile_bonus_cache_valid'] = wasmExports['tile_bonus_cache_valid'].value;
  _tile_checker_phase = Module['_tile_checker_phase'] = wasmExports['tile_checker_phase'].value;
  _tile_checker_phase_byte = Module['_tile_checker_phase_byte'] = wasmExports['tile_checker_phase_byte'].value;
  _tile_owner_grid_a = Module['_tile_owner_grid_a'] = wasmExports['tile_owner_grid_a'].value;
  _tile_owner_grid_b = Module['_tile_owner_grid_b'] = wasmExports['tile_owner_grid_b'].value;
  _tile_pixel_height = Module['_tile_pixel_height'] = wasmExports['tile_pixel_height'].value;
  _tile_pixel_width = Module['_tile_pixel_width'] = wasmExports['tile_pixel_width'].value;
  _tile_pixel_x = Module['_tile_pixel_x'] = wasmExports['tile_pixel_x'].value;
  _tile_pixel_y = Module['_tile_pixel_y'] = wasmExports['tile_pixel_y'].value;
  _tile_sheet_offset = Module['_tile_sheet_offset'] = wasmExports['tile_sheet_offset'].value;
  _tile_sheet_segment = Module['_tile_sheet_segment'] = wasmExports['tile_sheet_segment'].value;
  _timer_callback_pending = Module['_timer_callback_pending'] = wasmExports['timer_callback_pending'].value;
  _timer_callback_reentrant_count = Module['_timer_callback_reentrant_count'] = wasmExports['timer_callback_reentrant_count'].value;
  _timer_callback_running = Module['_timer_callback_running'] = wasmExports['timer_callback_running'].value;
  _timer_tick_hi = Module['_timer_tick_hi'] = wasmExports['timer_tick_hi'].value;
  _timer_tick_lo = Module['_timer_tick_lo'] = wasmExports['timer_tick_lo'].value;
  _tory_unrest_label = Module['_tory_unrest_label'] = wasmExports['tory_unrest_label'].value;
  _trade_gold_by_nation = Module['_trade_gold_by_nation'] = wasmExports['trade_gold_by_nation'].value;
  _trade_route_count = Module['_trade_route_count'] = wasmExports['trade_route_count'].value;
  _trade_tons_by_nation = Module['_trade_tons_by_nation'] = wasmExports['trade_tons_by_nation'].value;
  _tribe_colors = Module['_tribe_colors'] = wasmExports['tribe_colors'].value;
  _tribe_count = Module['_tribe_count'] = wasmExports['tribe_count'].value;
  _tribe_flags_by_offset = Module['_tribe_flags_by_offset'] = wasmExports['tribe_flags_by_offset'].value;
  _tribe_name_a_at_offset = Module['_tribe_name_a_at_offset'] = wasmExports['tribe_name_a_at_offset'].value;
  _tribe_name_b_at_offset = Module['_tribe_name_b_at_offset'] = wasmExports['tribe_name_b_at_offset'].value;
  _tribe_name_c_at_offset = Module['_tribe_name_c_at_offset'] = wasmExports['tribe_name_c_at_offset'].value;
  _tribe_plural_ids = Module['_tribe_plural_ids'] = wasmExports['tribe_plural_ids'].value;
  _tribe_policy_bytes = Module['_tribe_policy_bytes'] = wasmExports['tribe_policy_bytes'].value;
  _tribe_singular_ids = Module['_tribe_singular_ids'] = wasmExports['tribe_singular_ids'].value;
  _tribe_title_ids = Module['_tribe_title_ids'] = wasmExports['tribe_title_ids'].value;
  _turn = Module['_turn'] = wasmExports['turn'].value;
  _turn_processing = Module['_turn_processing'] = wasmExports['turn_processing'].value;
  _unit_artwork_bytes = Module['_unit_artwork_bytes'] = wasmExports['unit_artwork_bytes'].value;
  _unit_attack_base_by_offset = Module['_unit_attack_base_by_offset'] = wasmExports['unit_attack_base_by_offset'].value;
  _unit_cargo_at_offset = Module['_unit_cargo_at_offset'] = wasmExports['unit_cargo_at_offset'].value;
  _unit_colony_by_offset = Module['_unit_colony_by_offset'] = wasmExports['unit_colony_by_offset'].value;
  _unit_count = Module['_unit_count'] = wasmExports['unit_count'].value;
  _unit_cycle_by_offset = Module['_unit_cycle_by_offset'] = wasmExports['unit_cycle_by_offset'].value;
  _unit_goto_x_at_offset = Module['_unit_goto_x_at_offset'] = wasmExports['unit_goto_x_at_offset'].value;
  _unit_goto_y_at_offset = Module['_unit_goto_y_at_offset'] = wasmExports['unit_goto_y_at_offset'].value;
  _unit_order_at_offset = Module['_unit_order_at_offset'] = wasmExports['unit_order_at_offset'].value;
  _unit_order_by_offset = Module['_unit_order_by_offset'] = wasmExports['unit_order_by_offset'].value;
  _unit_prod_table = Module['_unit_prod_table'] = wasmExports['unit_prod_table'].value;
  _unit_profession_by_offset = Module['_unit_profession_by_offset'] = wasmExports['unit_profession_by_offset'].value;
  _unit_selection_mode = Module['_unit_selection_mode'] = wasmExports['unit_selection_mode'].value;
  _unit_target_x_by_offset = Module['_unit_target_x_by_offset'] = wasmExports['unit_target_x_by_offset'].value;
  _unit_target_y_by_offset = Module['_unit_target_y_by_offset'] = wasmExports['unit_target_y_by_offset'].value;
  _unit_tile_x_bytes = Module['_unit_tile_x_bytes'] = wasmExports['unit_tile_x_bytes'].value;
  _unit_tile_y_bytes = Module['_unit_tile_y_bytes'] = wasmExports['unit_tile_y_bytes'].value;
  _unit_type_at_offset = Module['_unit_type_at_offset'] = wasmExports['unit_type_at_offset'].value;
  _unit_type_by_offset = Module['_unit_type_by_offset'] = wasmExports['unit_type_by_offset'].value;
  _unit_type_bytes = Module['_unit_type_bytes'] = wasmExports['unit_type_bytes'].value;
  _unit_type_name_id_at_offset = Module['_unit_type_name_id_at_offset'] = wasmExports['unit_type_name_id_at_offset'].value;
  _unit_x_by_offset = Module['_unit_x_by_offset'] = wasmExports['unit_x_by_offset'].value;
  _unit_y_by_offset = Module['_unit_y_by_offset'] = wasmExports['unit_y_by_offset'].value;
  _unittypeprops_combat_attack_base_at_offset = Module['_unittypeprops_combat_attack_base_at_offset'] = wasmExports['unittypeprops_combat_attack_base_at_offset'].value;
  _unittypeprops_combat_defense_base_at_offset = Module['_unittypeprops_combat_defense_base_at_offset'] = wasmExports['unittypeprops_combat_defense_base_at_offset'].value;
  _unittypeprops_construction_hammer_base_at_offset = Module['_unittypeprops_construction_hammer_base_at_offset'] = wasmExports['unittypeprops_construction_hammer_base_at_offset'].value;
  _unittypeprops_construction_tool_base_at_offset = Module['_unittypeprops_construction_tool_base_at_offset'] = wasmExports['unittypeprops_construction_tool_base_at_offset'].value;
  _unittypeprops_move_budget_at_offset = Module['_unittypeprops_move_budget_at_offset'] = wasmExports['unittypeprops_move_budget_at_offset'].value;
  _unknown_profession_format = Module['_unknown_profession_format'] = wasmExports['unknown_profession_format'].value;
  _value_names = Module['_value_names'] = wasmExports['value_names'].value;
  _veteran_label = Module['_veteran_label'] = wasmExports['veteran_label'].value;
  _view_mask = Module['_view_mask'] = wasmExports['view_mask'].value;
  _view_nation_word = Module['_view_nation_word'] = wasmExports['view_nation_word'].value;
  _viewport_bottom = Module['_viewport_bottom'] = wasmExports['viewport_bottom'].value;
  _viewport_left = Module['_viewport_left'] = wasmExports['viewport_left'].value;
  _viewport_right = Module['_viewport_right'] = wasmExports['viewport_right'].value;
  _viewport_target_x = Module['_viewport_target_x'] = wasmExports['viewport_target_x'].value;
  _viewport_target_y = Module['_viewport_target_y'] = wasmExports['viewport_target_y'].value;
  _viewport_tile_x_adjust = Module['_viewport_tile_x_adjust'] = wasmExports['viewport_tile_x_adjust'].value;
  _viewport_tile_y_adjust = Module['_viewport_tile_y_adjust'] = wasmExports['viewport_tile_y_adjust'].value;
  _viewport_top = Module['_viewport_top'] = wasmExports['viewport_top'].value;
  _viewport_x = Module['_viewport_x'] = wasmExports['viewport_x'].value;
  _viewport_y = Module['_viewport_y'] = wasmExports['viewport_y'].value;
  _visibility_cursor_offset = Module['_visibility_cursor_offset'] = wasmExports['visibility_cursor_offset'].value;
  _visibility_cursor_segment = Module['_visibility_cursor_segment'] = wasmExports['visibility_cursor_segment'].value;
  _visibility_layer_offset = Module['_visibility_layer_offset'] = wasmExports['visibility_layer_offset'].value;
  _visibility_layer_segment = Module['_visibility_layer_segment'] = wasmExports['visibility_layer_segment'].value;
  _visit_unit_type_attack_by_offset = Module['_visit_unit_type_attack_by_offset'] = wasmExports['visit_unit_type_attack_by_offset'].value;
  _visit_unit_type_by_offset = Module['_visit_unit_type_by_offset'] = wasmExports['visit_unit_type_by_offset'].value;
  _wagon_train_limit_by_nation = Module['_wagon_train_limit_by_nation'] = wasmExports['wagon_train_limit_by_nation'].value;
  _wood_panel_resource = Module['_wood_panel_resource'] = wasmExports['wood_panel_resource'].value;
  _woodcut_display_flag = Module['_woodcut_display_flag'] = wasmExports['woodcut_display_flag'].value;
  _woodcut_extension = Module['_woodcut_extension'] = wasmExports['woodcut_extension'].value;
  _woodcut_file_prefix = Module['_woodcut_file_prefix'] = wasmExports['woodcut_file_prefix'].value;
  _woodcut_font_name = Module['_woodcut_font_name'] = wasmExports['woodcut_font_name'].value;
  _woodcut_frame_name = Module['_woodcut_frame_name'] = wasmExports['woodcut_frame_name'].value;
  _woodcut_nameplate_name = Module['_woodcut_nameplate_name'] = wasmExports['woodcut_nameplate_name'].value;
  _woodcut_option_byte = Module['_woodcut_option_byte'] = wasmExports['woodcut_option_byte'].value;
  _woodcut_palette_offset = Module['_woodcut_palette_offset'] = wasmExports['woodcut_palette_offset'].value;
  _woodcut_palette_segment = Module['_woodcut_palette_segment'] = wasmExports['woodcut_palette_segment'].value;
  _woodcut_text_file = Module['_woodcut_text_file'] = wasmExports['woodcut_text_file'].value;
  _woodcut_text_section = Module['_woodcut_text_section'] = wasmExports['woodcut_text_section'].value;
  _woodcut_title_separator = Module['_woodcut_title_separator'] = wasmExports['woodcut_title_separator'].value;
  _woodcut_year = Module['_woodcut_year'] = wasmExports['woodcut_year'].value;
  _worker_assignment_best_score = Module['_worker_assignment_best_score'] = wasmExports['worker_assignment_best_score'].value;
  _worker_assignment_best_yield = Module['_worker_assignment_best_yield'] = wasmExports['worker_assignment_best_yield'].value;
  _x_offsets = Module['_x_offsets'] = wasmExports['x_offsets'].value;
  _y_offsets = Module['_y_offsets'] = wasmExports['y_offsets'].value;
  _year = Module['_year'] = wasmExports['year'].value;
  _sprite_resource = Module['_sprite_resource'] = wasmExports['sprite_resource'].value;
  _seg005_heap_limit = Module['_seg005_heap_limit'] = wasmExports['seg005_heap_limit'].value;
  _crt_environment_vector = Module['_crt_environment_vector'] = wasmExports['crt_environment_vector'].value;
  _seg003_stack_bottom_ptr = Module['_seg003_stack_bottom_ptr'] = wasmExports['seg003_stack_bottom_ptr'].value;
  _seg005_exec_env_copy = Module['_seg005_exec_env_copy'] = wasmExports['seg005_exec_env_copy'].value;
  _seg005_crt_environ = Module['_seg005_crt_environ'] = wasmExports['seg005_crt_environ'].value;
  _current_nation = Module['_current_nation'] = wasmExports['current_nation'].value;
  _ovl05_nation_stats = Module['_ovl05_nation_stats'] = wasmExports['ovl05_nation_stats'].value;
  _current_colony = Module['_current_colony'] = wasmExports['current_colony'].value;
  _current_tribe = Module['_current_tribe'] = wasmExports['current_tribe'].value;
  _ovl05_village_row_ptr = Module['_ovl05_village_row_ptr'] = wasmExports['ovl05_village_row_ptr'].value;
  _current_native_nation = Module['_current_native_nation'] = wasmExports['current_native_nation'].value;
  _dialog_key_override_value = Module['_dialog_key_override_value'] = wasmExports['dialog_key_override_value'].value;
  _ovl24_text_cursor = Module['_ovl24_text_cursor'] = wasmExports['ovl24_text_cursor'].value;
  _seg005_audio_write_ptr = Module['_seg005_audio_write_ptr'] = wasmExports['seg005_audio_write_ptr'].value;
  _seg005_audio_read_ptr = Module['_seg005_audio_read_ptr'] = wasmExports['seg005_audio_read_ptr'].value;
}

var wasmImports = {
  /** @export */
  __call_sighandler: ___call_sighandler,
  /** @export */
  __syscall_fcntl64: ___syscall_fcntl64,
  /** @export */
  __syscall_fstat64: ___syscall_fstat64,
  /** @export */
  __syscall_getdents64: ___syscall_getdents64,
  /** @export */
  __syscall_ioctl: ___syscall_ioctl,
  /** @export */
  __syscall_lstat64: ___syscall_lstat64,
  /** @export */
  __syscall_newfstatat: ___syscall_newfstatat,
  /** @export */
  __syscall_openat: ___syscall_openat,
  /** @export */
  __syscall_stat64: ___syscall_stat64,
  /** @export */
  _abort_js: __abort_js,
  /** @export */
  _emscripten_runtime_keepalive_clear: __emscripten_runtime_keepalive_clear,
  /** @export */
  _setitimer_js: __setitimer_js,
  /** @export */
  clock_time_get: _clock_time_get,
  /** @export */
  eglBindAPI: _eglBindAPI,
  /** @export */
  eglChooseConfig: _eglChooseConfig,
  /** @export */
  eglCreateContext: _eglCreateContext,
  /** @export */
  eglCreateWindowSurface: _eglCreateWindowSurface,
  /** @export */
  eglDestroyContext: _eglDestroyContext,
  /** @export */
  eglDestroySurface: _eglDestroySurface,
  /** @export */
  eglGetConfigAttrib: _eglGetConfigAttrib,
  /** @export */
  eglGetDisplay: _eglGetDisplay,
  /** @export */
  eglGetError: _eglGetError,
  /** @export */
  eglInitialize: _eglInitialize,
  /** @export */
  eglMakeCurrent: _eglMakeCurrent,
  /** @export */
  eglQueryString: _eglQueryString,
  /** @export */
  eglSwapBuffers: _eglSwapBuffers,
  /** @export */
  eglSwapInterval: _eglSwapInterval,
  /** @export */
  eglTerminate: _eglTerminate,
  /** @export */
  eglWaitGL: _eglWaitGL,
  /** @export */
  eglWaitNative: _eglWaitNative,
  /** @export */
  emscripten_asm_const_int: _emscripten_asm_const_int,
  /** @export */
  emscripten_asm_const_int_sync_on_main_thread: _emscripten_asm_const_int_sync_on_main_thread,
  /** @export */
  emscripten_asm_const_ptr_sync_on_main_thread: _emscripten_asm_const_ptr_sync_on_main_thread,
  /** @export */
  emscripten_cancel_main_loop: _emscripten_cancel_main_loop,
  /** @export */
  emscripten_date_now: _emscripten_date_now,
  /** @export */
  emscripten_exit_fullscreen: _emscripten_exit_fullscreen,
  /** @export */
  emscripten_exit_pointerlock: _emscripten_exit_pointerlock,
  /** @export */
  emscripten_force_exit: _emscripten_force_exit,
  /** @export */
  emscripten_get_device_pixel_ratio: _emscripten_get_device_pixel_ratio,
  /** @export */
  emscripten_get_element_css_size: _emscripten_get_element_css_size,
  /** @export */
  emscripten_get_gamepad_status: _emscripten_get_gamepad_status,
  /** @export */
  emscripten_get_now: _emscripten_get_now,
  /** @export */
  emscripten_get_num_gamepads: _emscripten_get_num_gamepads,
  /** @export */
  emscripten_get_screen_size: _emscripten_get_screen_size,
  /** @export */
  emscripten_glActiveTexture: _emscripten_glActiveTexture,
  /** @export */
  emscripten_glAttachShader: _emscripten_glAttachShader,
  /** @export */
  emscripten_glBeginQueryEXT: _emscripten_glBeginQueryEXT,
  /** @export */
  emscripten_glBindAttribLocation: _emscripten_glBindAttribLocation,
  /** @export */
  emscripten_glBindBuffer: _emscripten_glBindBuffer,
  /** @export */
  emscripten_glBindFramebuffer: _emscripten_glBindFramebuffer,
  /** @export */
  emscripten_glBindRenderbuffer: _emscripten_glBindRenderbuffer,
  /** @export */
  emscripten_glBindTexture: _emscripten_glBindTexture,
  /** @export */
  emscripten_glBindVertexArrayOES: _emscripten_glBindVertexArrayOES,
  /** @export */
  emscripten_glBlendColor: _emscripten_glBlendColor,
  /** @export */
  emscripten_glBlendEquation: _emscripten_glBlendEquation,
  /** @export */
  emscripten_glBlendEquationSeparate: _emscripten_glBlendEquationSeparate,
  /** @export */
  emscripten_glBlendFunc: _emscripten_glBlendFunc,
  /** @export */
  emscripten_glBlendFuncSeparate: _emscripten_glBlendFuncSeparate,
  /** @export */
  emscripten_glBufferData: _emscripten_glBufferData,
  /** @export */
  emscripten_glBufferSubData: _emscripten_glBufferSubData,
  /** @export */
  emscripten_glCheckFramebufferStatus: _emscripten_glCheckFramebufferStatus,
  /** @export */
  emscripten_glClear: _emscripten_glClear,
  /** @export */
  emscripten_glClearColor: _emscripten_glClearColor,
  /** @export */
  emscripten_glClearDepthf: _emscripten_glClearDepthf,
  /** @export */
  emscripten_glClearStencil: _emscripten_glClearStencil,
  /** @export */
  emscripten_glClipControlEXT: _emscripten_glClipControlEXT,
  /** @export */
  emscripten_glColorMask: _emscripten_glColorMask,
  /** @export */
  emscripten_glCompileShader: _emscripten_glCompileShader,
  /** @export */
  emscripten_glCompressedTexImage2D: _emscripten_glCompressedTexImage2D,
  /** @export */
  emscripten_glCompressedTexSubImage2D: _emscripten_glCompressedTexSubImage2D,
  /** @export */
  emscripten_glCopyTexImage2D: _emscripten_glCopyTexImage2D,
  /** @export */
  emscripten_glCopyTexSubImage2D: _emscripten_glCopyTexSubImage2D,
  /** @export */
  emscripten_glCreateProgram: _emscripten_glCreateProgram,
  /** @export */
  emscripten_glCreateShader: _emscripten_glCreateShader,
  /** @export */
  emscripten_glCullFace: _emscripten_glCullFace,
  /** @export */
  emscripten_glDeleteBuffers: _emscripten_glDeleteBuffers,
  /** @export */
  emscripten_glDeleteFramebuffers: _emscripten_glDeleteFramebuffers,
  /** @export */
  emscripten_glDeleteProgram: _emscripten_glDeleteProgram,
  /** @export */
  emscripten_glDeleteQueriesEXT: _emscripten_glDeleteQueriesEXT,
  /** @export */
  emscripten_glDeleteRenderbuffers: _emscripten_glDeleteRenderbuffers,
  /** @export */
  emscripten_glDeleteShader: _emscripten_glDeleteShader,
  /** @export */
  emscripten_glDeleteTextures: _emscripten_glDeleteTextures,
  /** @export */
  emscripten_glDeleteVertexArraysOES: _emscripten_glDeleteVertexArraysOES,
  /** @export */
  emscripten_glDepthFunc: _emscripten_glDepthFunc,
  /** @export */
  emscripten_glDepthMask: _emscripten_glDepthMask,
  /** @export */
  emscripten_glDepthRangef: _emscripten_glDepthRangef,
  /** @export */
  emscripten_glDetachShader: _emscripten_glDetachShader,
  /** @export */
  emscripten_glDisable: _emscripten_glDisable,
  /** @export */
  emscripten_glDisableVertexAttribArray: _emscripten_glDisableVertexAttribArray,
  /** @export */
  emscripten_glDrawArrays: _emscripten_glDrawArrays,
  /** @export */
  emscripten_glDrawArraysInstancedANGLE: _emscripten_glDrawArraysInstancedANGLE,
  /** @export */
  emscripten_glDrawBuffersWEBGL: _emscripten_glDrawBuffersWEBGL,
  /** @export */
  emscripten_glDrawElements: _emscripten_glDrawElements,
  /** @export */
  emscripten_glDrawElementsInstancedANGLE: _emscripten_glDrawElementsInstancedANGLE,
  /** @export */
  emscripten_glEnable: _emscripten_glEnable,
  /** @export */
  emscripten_glEnableVertexAttribArray: _emscripten_glEnableVertexAttribArray,
  /** @export */
  emscripten_glEndQueryEXT: _emscripten_glEndQueryEXT,
  /** @export */
  emscripten_glFinish: _emscripten_glFinish,
  /** @export */
  emscripten_glFlush: _emscripten_glFlush,
  /** @export */
  emscripten_glFramebufferRenderbuffer: _emscripten_glFramebufferRenderbuffer,
  /** @export */
  emscripten_glFramebufferTexture2D: _emscripten_glFramebufferTexture2D,
  /** @export */
  emscripten_glFrontFace: _emscripten_glFrontFace,
  /** @export */
  emscripten_glGenBuffers: _emscripten_glGenBuffers,
  /** @export */
  emscripten_glGenFramebuffers: _emscripten_glGenFramebuffers,
  /** @export */
  emscripten_glGenQueriesEXT: _emscripten_glGenQueriesEXT,
  /** @export */
  emscripten_glGenRenderbuffers: _emscripten_glGenRenderbuffers,
  /** @export */
  emscripten_glGenTextures: _emscripten_glGenTextures,
  /** @export */
  emscripten_glGenVertexArraysOES: _emscripten_glGenVertexArraysOES,
  /** @export */
  emscripten_glGenerateMipmap: _emscripten_glGenerateMipmap,
  /** @export */
  emscripten_glGetActiveAttrib: _emscripten_glGetActiveAttrib,
  /** @export */
  emscripten_glGetActiveUniform: _emscripten_glGetActiveUniform,
  /** @export */
  emscripten_glGetAttachedShaders: _emscripten_glGetAttachedShaders,
  /** @export */
  emscripten_glGetAttribLocation: _emscripten_glGetAttribLocation,
  /** @export */
  emscripten_glGetBooleanv: _emscripten_glGetBooleanv,
  /** @export */
  emscripten_glGetBufferParameteriv: _emscripten_glGetBufferParameteriv,
  /** @export */
  emscripten_glGetError: _emscripten_glGetError,
  /** @export */
  emscripten_glGetFloatv: _emscripten_glGetFloatv,
  /** @export */
  emscripten_glGetFramebufferAttachmentParameteriv: _emscripten_glGetFramebufferAttachmentParameteriv,
  /** @export */
  emscripten_glGetIntegerv: _emscripten_glGetIntegerv,
  /** @export */
  emscripten_glGetProgramInfoLog: _emscripten_glGetProgramInfoLog,
  /** @export */
  emscripten_glGetProgramiv: _emscripten_glGetProgramiv,
  /** @export */
  emscripten_glGetQueryObjecti64vEXT: _emscripten_glGetQueryObjecti64vEXT,
  /** @export */
  emscripten_glGetQueryObjectivEXT: _emscripten_glGetQueryObjectivEXT,
  /** @export */
  emscripten_glGetQueryObjectui64vEXT: _emscripten_glGetQueryObjectui64vEXT,
  /** @export */
  emscripten_glGetQueryObjectuivEXT: _emscripten_glGetQueryObjectuivEXT,
  /** @export */
  emscripten_glGetQueryivEXT: _emscripten_glGetQueryivEXT,
  /** @export */
  emscripten_glGetRenderbufferParameteriv: _emscripten_glGetRenderbufferParameteriv,
  /** @export */
  emscripten_glGetShaderInfoLog: _emscripten_glGetShaderInfoLog,
  /** @export */
  emscripten_glGetShaderPrecisionFormat: _emscripten_glGetShaderPrecisionFormat,
  /** @export */
  emscripten_glGetShaderSource: _emscripten_glGetShaderSource,
  /** @export */
  emscripten_glGetShaderiv: _emscripten_glGetShaderiv,
  /** @export */
  emscripten_glGetString: _emscripten_glGetString,
  /** @export */
  emscripten_glGetTexParameterfv: _emscripten_glGetTexParameterfv,
  /** @export */
  emscripten_glGetTexParameteriv: _emscripten_glGetTexParameteriv,
  /** @export */
  emscripten_glGetUniformLocation: _emscripten_glGetUniformLocation,
  /** @export */
  emscripten_glGetUniformfv: _emscripten_glGetUniformfv,
  /** @export */
  emscripten_glGetUniformiv: _emscripten_glGetUniformiv,
  /** @export */
  emscripten_glGetVertexAttribPointerv: _emscripten_glGetVertexAttribPointerv,
  /** @export */
  emscripten_glGetVertexAttribfv: _emscripten_glGetVertexAttribfv,
  /** @export */
  emscripten_glGetVertexAttribiv: _emscripten_glGetVertexAttribiv,
  /** @export */
  emscripten_glHint: _emscripten_glHint,
  /** @export */
  emscripten_glIsBuffer: _emscripten_glIsBuffer,
  /** @export */
  emscripten_glIsEnabled: _emscripten_glIsEnabled,
  /** @export */
  emscripten_glIsFramebuffer: _emscripten_glIsFramebuffer,
  /** @export */
  emscripten_glIsProgram: _emscripten_glIsProgram,
  /** @export */
  emscripten_glIsQueryEXT: _emscripten_glIsQueryEXT,
  /** @export */
  emscripten_glIsRenderbuffer: _emscripten_glIsRenderbuffer,
  /** @export */
  emscripten_glIsShader: _emscripten_glIsShader,
  /** @export */
  emscripten_glIsTexture: _emscripten_glIsTexture,
  /** @export */
  emscripten_glIsVertexArrayOES: _emscripten_glIsVertexArrayOES,
  /** @export */
  emscripten_glLineWidth: _emscripten_glLineWidth,
  /** @export */
  emscripten_glLinkProgram: _emscripten_glLinkProgram,
  /** @export */
  emscripten_glPixelStorei: _emscripten_glPixelStorei,
  /** @export */
  emscripten_glPolygonModeWEBGL: _emscripten_glPolygonModeWEBGL,
  /** @export */
  emscripten_glPolygonOffset: _emscripten_glPolygonOffset,
  /** @export */
  emscripten_glPolygonOffsetClampEXT: _emscripten_glPolygonOffsetClampEXT,
  /** @export */
  emscripten_glQueryCounterEXT: _emscripten_glQueryCounterEXT,
  /** @export */
  emscripten_glReadPixels: _emscripten_glReadPixels,
  /** @export */
  emscripten_glReleaseShaderCompiler: _emscripten_glReleaseShaderCompiler,
  /** @export */
  emscripten_glRenderbufferStorage: _emscripten_glRenderbufferStorage,
  /** @export */
  emscripten_glSampleCoverage: _emscripten_glSampleCoverage,
  /** @export */
  emscripten_glScissor: _emscripten_glScissor,
  /** @export */
  emscripten_glShaderBinary: _emscripten_glShaderBinary,
  /** @export */
  emscripten_glShaderSource: _emscripten_glShaderSource,
  /** @export */
  emscripten_glStencilFunc: _emscripten_glStencilFunc,
  /** @export */
  emscripten_glStencilFuncSeparate: _emscripten_glStencilFuncSeparate,
  /** @export */
  emscripten_glStencilMask: _emscripten_glStencilMask,
  /** @export */
  emscripten_glStencilMaskSeparate: _emscripten_glStencilMaskSeparate,
  /** @export */
  emscripten_glStencilOp: _emscripten_glStencilOp,
  /** @export */
  emscripten_glStencilOpSeparate: _emscripten_glStencilOpSeparate,
  /** @export */
  emscripten_glTexImage2D: _emscripten_glTexImage2D,
  /** @export */
  emscripten_glTexParameterf: _emscripten_glTexParameterf,
  /** @export */
  emscripten_glTexParameterfv: _emscripten_glTexParameterfv,
  /** @export */
  emscripten_glTexParameteri: _emscripten_glTexParameteri,
  /** @export */
  emscripten_glTexParameteriv: _emscripten_glTexParameteriv,
  /** @export */
  emscripten_glTexSubImage2D: _emscripten_glTexSubImage2D,
  /** @export */
  emscripten_glUniform1f: _emscripten_glUniform1f,
  /** @export */
  emscripten_glUniform1fv: _emscripten_glUniform1fv,
  /** @export */
  emscripten_glUniform1i: _emscripten_glUniform1i,
  /** @export */
  emscripten_glUniform1iv: _emscripten_glUniform1iv,
  /** @export */
  emscripten_glUniform2f: _emscripten_glUniform2f,
  /** @export */
  emscripten_glUniform2fv: _emscripten_glUniform2fv,
  /** @export */
  emscripten_glUniform2i: _emscripten_glUniform2i,
  /** @export */
  emscripten_glUniform2iv: _emscripten_glUniform2iv,
  /** @export */
  emscripten_glUniform3f: _emscripten_glUniform3f,
  /** @export */
  emscripten_glUniform3fv: _emscripten_glUniform3fv,
  /** @export */
  emscripten_glUniform3i: _emscripten_glUniform3i,
  /** @export */
  emscripten_glUniform3iv: _emscripten_glUniform3iv,
  /** @export */
  emscripten_glUniform4f: _emscripten_glUniform4f,
  /** @export */
  emscripten_glUniform4fv: _emscripten_glUniform4fv,
  /** @export */
  emscripten_glUniform4i: _emscripten_glUniform4i,
  /** @export */
  emscripten_glUniform4iv: _emscripten_glUniform4iv,
  /** @export */
  emscripten_glUniformMatrix2fv: _emscripten_glUniformMatrix2fv,
  /** @export */
  emscripten_glUniformMatrix3fv: _emscripten_glUniformMatrix3fv,
  /** @export */
  emscripten_glUniformMatrix4fv: _emscripten_glUniformMatrix4fv,
  /** @export */
  emscripten_glUseProgram: _emscripten_glUseProgram,
  /** @export */
  emscripten_glValidateProgram: _emscripten_glValidateProgram,
  /** @export */
  emscripten_glVertexAttrib1f: _emscripten_glVertexAttrib1f,
  /** @export */
  emscripten_glVertexAttrib1fv: _emscripten_glVertexAttrib1fv,
  /** @export */
  emscripten_glVertexAttrib2f: _emscripten_glVertexAttrib2f,
  /** @export */
  emscripten_glVertexAttrib2fv: _emscripten_glVertexAttrib2fv,
  /** @export */
  emscripten_glVertexAttrib3f: _emscripten_glVertexAttrib3f,
  /** @export */
  emscripten_glVertexAttrib3fv: _emscripten_glVertexAttrib3fv,
  /** @export */
  emscripten_glVertexAttrib4f: _emscripten_glVertexAttrib4f,
  /** @export */
  emscripten_glVertexAttrib4fv: _emscripten_glVertexAttrib4fv,
  /** @export */
  emscripten_glVertexAttribDivisorANGLE: _emscripten_glVertexAttribDivisorANGLE,
  /** @export */
  emscripten_glVertexAttribPointer: _emscripten_glVertexAttribPointer,
  /** @export */
  emscripten_glViewport: _emscripten_glViewport,
  /** @export */
  emscripten_has_asyncify: _emscripten_has_asyncify,
  /** @export */
  emscripten_request_fullscreen_strategy: _emscripten_request_fullscreen_strategy,
  /** @export */
  emscripten_request_pointerlock: _emscripten_request_pointerlock,
  /** @export */
  emscripten_resize_heap: _emscripten_resize_heap,
  /** @export */
  emscripten_sample_gamepad_data: _emscripten_sample_gamepad_data,
  /** @export */
  emscripten_set_beforeunload_callback_on_thread: _emscripten_set_beforeunload_callback_on_thread,
  /** @export */
  emscripten_set_blur_callback_on_thread: _emscripten_set_blur_callback_on_thread,
  /** @export */
  emscripten_set_canvas_element_size: _emscripten_set_canvas_element_size,
  /** @export */
  emscripten_set_element_css_size: _emscripten_set_element_css_size,
  /** @export */
  emscripten_set_focus_callback_on_thread: _emscripten_set_focus_callback_on_thread,
  /** @export */
  emscripten_set_fullscreenchange_callback_on_thread: _emscripten_set_fullscreenchange_callback_on_thread,
  /** @export */
  emscripten_set_gamepadconnected_callback_on_thread: _emscripten_set_gamepadconnected_callback_on_thread,
  /** @export */
  emscripten_set_gamepaddisconnected_callback_on_thread: _emscripten_set_gamepaddisconnected_callback_on_thread,
  /** @export */
  emscripten_set_keydown_callback_on_thread: _emscripten_set_keydown_callback_on_thread,
  /** @export */
  emscripten_set_keypress_callback_on_thread: _emscripten_set_keypress_callback_on_thread,
  /** @export */
  emscripten_set_keyup_callback_on_thread: _emscripten_set_keyup_callback_on_thread,
  /** @export */
  emscripten_set_mousedown_callback_on_thread: _emscripten_set_mousedown_callback_on_thread,
  /** @export */
  emscripten_set_mouseenter_callback_on_thread: _emscripten_set_mouseenter_callback_on_thread,
  /** @export */
  emscripten_set_mouseleave_callback_on_thread: _emscripten_set_mouseleave_callback_on_thread,
  /** @export */
  emscripten_set_mousemove_callback_on_thread: _emscripten_set_mousemove_callback_on_thread,
  /** @export */
  emscripten_set_mouseup_callback_on_thread: _emscripten_set_mouseup_callback_on_thread,
  /** @export */
  emscripten_set_pointerlockchange_callback_on_thread: _emscripten_set_pointerlockchange_callback_on_thread,
  /** @export */
  emscripten_set_resize_callback_on_thread: _emscripten_set_resize_callback_on_thread,
  /** @export */
  emscripten_set_touchcancel_callback_on_thread: _emscripten_set_touchcancel_callback_on_thread,
  /** @export */
  emscripten_set_touchend_callback_on_thread: _emscripten_set_touchend_callback_on_thread,
  /** @export */
  emscripten_set_touchmove_callback_on_thread: _emscripten_set_touchmove_callback_on_thread,
  /** @export */
  emscripten_set_touchstart_callback_on_thread: _emscripten_set_touchstart_callback_on_thread,
  /** @export */
  emscripten_set_visibilitychange_callback_on_thread: _emscripten_set_visibilitychange_callback_on_thread,
  /** @export */
  emscripten_set_wheel_callback_on_thread: _emscripten_set_wheel_callback_on_thread,
  /** @export */
  emscripten_set_window_title: _emscripten_set_window_title,
  /** @export */
  emscripten_sleep: _emscripten_sleep,
  /** @export */
  environ_get: _environ_get,
  /** @export */
  environ_sizes_get: _environ_sizes_get,
  /** @export */
  exit: _exit,
  /** @export */
  fd_close: _fd_close,
  /** @export */
  fd_read: _fd_read,
  /** @export */
  fd_seek: _fd_seek,
  /** @export */
  fd_write: _fd_write,
  /** @export */
  proc_exit: _proc_exit
};


// include: postamble.js
// === Auto-generated postamble setup entry stuff ===

function callMain(args = []) {

  var entryFunction = _main;

  args.unshift(thisProgram);

  var argc = args.length;
  var argv = stackAlloc((argc + 1) * 4);
  var argv_ptr = argv;
  for (var arg of args) {
    HEAPU32[((argv_ptr)>>2)] = stringToUTF8OnStack(arg);
    argv_ptr += 4;
  }
  HEAPU32[((argv_ptr)>>2)] = 0;

  try {

    var ret = entryFunction(argc, argv);

    // if we're not running an evented main loop, it's time to exit
    exitJS(ret, /* implicit = */ true);
    return ret;
  } catch (e) {
    return handleException(e);
  }
}

async function run(args = programArgs) {

  preRun();

  if (runDependencies) {
    await resolveRunDependencies();
  }

  var setStatus = Module['setStatus'];
  if (setStatus) {
    setStatus('Running...');
    // Yield to the event loop to allow the browser to paint "Running..."
    await new Promise((resolve) => setTimeout(resolve, 1));
    // Then we want to clear the status text, but only after the rest of this function runs.
    setTimeout(setStatus, 1, '');
  }

  if (ABORT) return;

  initRuntime();

  // No ATMAINS hooks

  Module['onRuntimeInitialized']?.();

  var noInitialRun = Module['noInitialRun'] || false;
  if (!noInitialRun) callMain(args);

  postRun();
}

var wasmExports;

// In modularize mode the generated code is within a factory function so we
// can use await here (since it's not top-level-await).
wasmExports = await createWasm();
await run();

// end include: postamble.js

// include: postamble_modularize.js
// In MODULARIZE mode we wrap the generated code in a factory function
// and return either the Module itself, or a promise of the module.

// end include: postamble_modularize.js



    return Module;
  };
})();

// Export using a UMD style export, or ES6 exports if selected
if (typeof exports === 'object' && typeof module === 'object') {
  module.exports = CreateColonizeNative39;
  // This default export looks redundant, but it allows TS to import this
  // commonjs style module.
  module.exports.default = CreateColonizeNative39;
} else if (typeof define === 'function' && define['amd'])
  define([], () => CreateColonizeNative39);

