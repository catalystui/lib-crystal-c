# AGENTS.md

## 1. Structure

This file is the primary development context for CatalystUI Crystal. Read and follow it whenever working in this repository.

Maintain exactly these eight top-level sections, in order:

1. Structure — purpose, organization, and editing rules.
2. Programming Contracts — architecture and programming guarantees.
3. Documentation — contracts and conventions for `docs/`.
4. Dependencies — permitted libraries and dependency approval.
5. Implementation Files — source organization and filenames.
6. Code Formatting — source style and in-code documentation.
7. AI Context — persistent agent context and deviations.
8. Library-specific Context — durable knowledge specific to the library.

Do not change this structure or Sections 1–6 without explicit owner approval. Only the contents of Sections 7–8 may be edited independently; neither may override protected instructions or explicit approval requirements. Keep updates brief, retain only essential details, and compact the file whenever editing it by removing obsolete or redundant context (protected instructions may only be compacted with approval). Prefer confirming changes with the owner.

## 2. Programming Contracts

### Development

- Implement applicable CatalystUI specifications, including FDEFSPEC and FRELSPEC; follow Core's foundational contracts and applicable layer specifications. Crystal is the native windowing ABI implementing Layer 2: Window. Provide portable windowing and system interaction contracts; keep rendering and higher-level UI components outside Crystal's scope.
- The owner defines architecture and contracts. Ask clarifying questions before or during implementation whenever intent, scope, or design is uncertain. Explain the necessity and consequences of foundational changes (including fixes, APIs, representations, helpers, and behavior); obtain explicit approval first. Never modify or bypass Numeric Definitions, Codepoint, Text Encoding, or Operation Status to simplify another implementation. Report conflicts or missing concepts rather than inventing replacements or restoring removed designs.
- Prefer simple, direct, explicit implementations without speculative abstractions or duplicated algorithms. Before stability, legacy API/ABI compatibility is not required; avoid obsolete shims and parallel APIs. Keep affected code, callers, wrappers, existing verification, and references consistent within the approved scope.
- Avoid string comparisons whenever possible. Always prefer enumerated numeric identifiers (enums or equivalent Catalyst-defined constants with an explicit underlying representation) over strings for identifiers, keys representing known alternatives, states, dispatch, and control flow. Treat text as data, not as a substitute for an enumerated contract. If an implementation requires strings from CATSTLIB or any other text representation involving persistent string storage or embedded string operations, stop and obtain explicit owner approval before introducing that usage. Explain why enumerated identifiers or other non-string alternatives are insufficient and identify the minimum necessary string storage and operations.
- README.md is human-facing; do not use it as development context. Editing it requires explicit approval except for documentation synchronization permitted by Section 3. Never write or modify tests, CI workflows, or repository-level instructions without explicit approval, except Sections 7–8 of this file.
- Existing builds and verification programs may be run. Where applicable, verify C90/C++98 and C99/C++11 headers and builds, optional-width fallbacks, relevant native targets, wrappers, normal/boundary/no-op/failure behavior, all four Result bytes, resource lifetimes, supported/unavailable platform paths, and equivalent arithmetic paths. Review representation assumptions and claimed optimization benefits independently; never violate caller preconditions. Cross-compilation does not establish hardware execution. Report checks, limitations, conflicts, and unverified behavior.
- Keep commits focused, authorized, and cohesive, with concise imperative subjects.

### Numerics and arithmetic

8-bit arithmetic is Core's minimum compatibility guarantee and the foundational portability baseline, not a performance target or a requirement to emulate unavailable native capabilities in Crystal.

- Catalyst Numeric Definitions guarantee exact representations; language compliance alone does not establish Catalyst compatibility. Native types implement Catalyst types, not substitute for them. Use only Catalyst-defined numeric types for portable arithmetic, including intermediates; do not rely on wider implicit promotions or bypass unavailable representations.
- `CATALYST_SUPPORTS_*` indicates representational availability, not processor width or performance. Guard optional types and arithmetic with `#if CATALYST_SUPPORTS_*`, not `#ifdef`. Preserve byte-compatible arithmetic wherever the contract permits; document and guard genuine wider representation and native capability requirements rather than emulating unavailable functionality. Select wider Catalyst arithmetic at compile time when substantially beneficial, in 64-, 32-, 16-, then 8-bit order, omitting widths without distinct benefit. Guard only representations actually required; all paths preserve mathematical behavior and observable guarantees. Optional interfaces and consumers may establish genuine minimum representation requirements.
- Reuse Core's shared arithmetic and conversion primitives; additions to CATALYST require approval of their contracts and interfaces. Account for promotions, overflow, truncation, signedness, and shift behavior. Never impose native floating-point arithmetic or optional wider instructions on unrelated portable operations.
- Preserve defined byte order and logical representations; do not assume native endianness, alignment, padding, or integer layout. Codepoint uses native `CATALYST_UINT` when `CATALYST_SUPPORTS_32BIT` is true, otherwise four MSB-first bytes (`byte0`–`byte3`). UTF-16LE code units use native `CATALYST_USHORT` when `CATALYST_SUPPORTS_16BIT` is true, otherwise `lsb`, then `msb`. Both logical values are independent of native byte order. Never serialize Codepoint object storage; explicitly serialize and deserialize UTF-16LE in low-byte-first order rather than reinterpreting native code-unit buffers.
- Preserve the pointer-width scalar ABI of `CATALYST_NINT`/`CATALYST_NUINT` for addresses, sizes, counts, and indices, including one-byte pointers. Do not assume a wider minimum or use these types to circumvent support guarantees. New ABI conversion helpers require approval.

### Language and ABI

- Public headers target C90; implementations and wrappers target C++98. Use newer standards only through language-standard guards or approved native platform requirements. Preserve include guards, `extern "C"`, exports, const/read-write distinctions, ownership, lifetimes, alignment, and buffer contracts.
- Language-version-specific headers and implementations (e.g. `catalyst.c90.h` and `catalyst.c99.h`) are permitted only when they substantially simplify implementation or improve performance. Select them at compile time using the applicable language-standard guards. Preserve equivalent public contracts, representations, behavior, and ABI guarantees across supported language versions; prefer shared implementations when specialization provides no meaningful benefit.
- Keep C++ definitions in `.hpp`; preserve Core's approved shared C/C++ representations. Arrays crossing the C ABI use actual C element types. C++ wrappers are thin inline forwards without duplicated logic.
- Use Catalyst types and `BOOL`/`TRUE`/`FALSE` (C: `CATALYST_BOOL`/`CATALYST_TRUE`/`CATALYST_FALSE`). No native numeric substitutes, native booleans, exceptions, references, STL containers, or heap abstractions in portable Crystal without approval. Confine unavoidable native API types and operations to approved platform boundaries.

### Validation and function contracts

- **Caller:** Establish documented preconditions (valid initialized objects/handles, pointers, extents, termination, direct-access indices, alignment, lifetime, non-overlap, synchronization). Crystal assumes these hold; violations are outside its guarantees. Document public and private preconditions without redundant rechecks or parallel checked variants.
- **Function:** Validate operational conditions even with valid inputs: malformed data, unrepresentable values, insufficient capacity, overflow, allocation/I/O/dependency/cleanup failures, and failed retrieval. Validate during the operation before unsafe access or irreversible changes; never exceed accessible extents or disguise operational failures as caller preconditions.
- Establish and preserve valid internal state. Trust established guarantees rather than repeatedly inspecting metadata for misuse or arbitrary corruption. Preserve promised failure state, release resources, and report genuine operational failures. Document output validity for every outcome.
- Select the first applicable return convention for the approved contract:
  1. Warning/error/fatal outcome must be distinguished: return `CATALYST_RESULT` (`RESULT` in C++) by value; additional data via output arguments.
  2. Single ordinary value: return its Catalyst type directly.
  3. Otherwise: return `void`; mutate storage or write output arguments.
- Ordinary zero, false, equality, absence, emptiness, carry/borrow, and no-op are not inherently failures. Multiple outputs alone do not require a Result. Do not invent sentinel failures or success-only Results; reporting operations retain documented no-op contracts.
- Report at the outermost boundary owning operational validation and failure handling. Use non-reporting primitives once preconditions are established; internal steps report when their caller must distinguish a warning or failure. Never suppress required diagnostics for performance. Apply these rules equally to exports, wrappers, and private helpers.
- Changes to intended behavior or approved validation/reporting boundaries require approval. Preserve Core's text encoding units, BOM, terminator, substitution, and buffer contracts where applicable.
- Benchmark equivalent work including output storage and status consumption; report absolute time, frequency, and relative overhead. Instruction counts are not timings. Core's numeric performance thresholds do not automatically apply to native calls.

### Operation results

`RESULT` represents four ordered bytes: status, context, operation, detail. Guarded `UINT` packing, conversion, and operations in `0xSSCCOODD` order are valid; preserve the four-field C ABI and by-value return. No exceptions, result output pointers, last-result state, or larger combined return structures.

- **Status:** Use the most specific FDEFSPEC code. Undefined codes are reserved.
- **Context:** Unique per module; fixed method ID on every reporting return, including success and no-op. Zero means unspecified, not success.
- **Operation:** Unique per method and reporting site, including success. Distinct sites never share an opcode; one site may have multiple details. Obsolete IDs need not be retained before stability.
- **Detail:** Meaning precedence: status > context > operation. Include useful information without duplication; zero when unused. `ERROR_INVALID_ARGUMENT` uses the zero-based index in the full signature, including by-value arguments.
- Dependency failures preserve applicable status, fatal severity, and useful detail while retaining the reporting method's context and call-site opcode. Do not blindly copy fields or default to `ERROR_DEPENDENCY_FAILURE`.
- Define assignments before implementation. Construct `return RESULT(...);` with defined status constants on reporting exits and use defined severity helpers when inspecting Results. Non-reporting functions do not construct, propagate, or document Results.

## 3. Documentation

- Synchronizing documentation with authorized version changes and public module, type, constant, or function additions and removals is required and does not require separate approval. Limit changes to affected descriptions, declarations, contracts, summaries, navigation, dependencies, and examples in README.md and docs/. Include synchronization in the same commit as the authorized change. This does not authorize the underlying implementation or version change.
- Treat this repository's `CMakeLists.txt` version metadata (`metadata(...)`) as the authoritative library version. Whenever it changes, synchronize all references to the current library version throughout the repository within the same commit. Preserve historical versions, specification revisions, and dependency versions. Protected files still require explicit approval.
- All other documentation changes require explicit owner approval. Report discrepancies between documentation and implementation rather than silently changing established contracts.
- Specifications define concepts, explanatory documentation teaches them, and references describe actual contracts. Follow Core's existing documentation style and structure; keep source, wrappers, existing verification, and documentation consistent. Report discrepancies instead of silently reconciling them. Use concise, exact terminology; no redundant prose, task histories, or agent memory.
- Preserve Overview, Assumptions, and API Reference (last), with `docs/manifest.json` navigation and `"alignment": "block"` per page. Overview aligns with README; Assumptions explains shared architecture, arithmetic, validation, and reporting. New guides require approval. Do not duplicate contracts or add module-level Conventions sections. If unsure where information belongs, ask the owner and obtain approval before placing it.
- Maintain one comprehensive `docs/lang/en-US/api-reference/<module>/index.md` per module, linked from the reference index. Include headers, namespace, **Library:** actual linker name or Header-only, **Dependencies:** when applicable, concise Usage Notes for shared module contracts before the summary, and linked macro/type/constant/function summaries and details. Keep individual contracts with their declarations.
- Type details: description before declaration/representation, fields, and C++ equivalent where provided. Show concrete, typed **C90:**/**C99+:** examples when different. Explain target-dependent alternatives and optional representation guards, including unavailable variants. Use the availability badge after the heading/description, not a separate REQUIRES paragraph: `<span data-heading-badge="MACRO" data-heading-badge-background="#b4232c" data-heading-badge-color="#ffffff" title="Requires MACRO to be 1"></span>`.
- Function details: exact C name heading, fenced C signature, description, **Parameters:** individual entries (not a table), **Returns:** for ordinary values or **Results:** for Results, and targeted **See Also:** where useful. Use Markdown hard line breaks for consecutive metadata/parameter/field entries; separate See Also. Document units, capacities, nullability, preconditions, ownership, failure outputs, and edge cases.
- Reporting methods: **Context:** `0xCC` immediately before a **Results:** table with exactly `Result | Status | Operation | Detail`. One row per distinct result, including each fixed detail. First column: uppercase `0xSSCCOODD` in logical byte order regardless of endianness; other columns describe meaning, not redundant bytes. Document genuine variable ranges/patterns; em dash only for unused fields, not meaningful zero. Link specifications to the live website.

## 4. Dependencies

- Use CATALYST and approved Catalyst libraries for all available functionality. Do not use C/C++ standard-library headers, functions, containers, utilities, allocation, parsing, or any other non-Catalyst libraries without explicit approval. Native OS APIs, platform SDKs, system libraries, compiler/runtime facilities, and independent verification dependencies are not automatic exceptions.
- Before implementing, determine the minimum necessary dependencies for the complete implementation, including every affected platform. Reuse Catalyst functionality wherever available. If Catalyst functionality might be missing, report the gap and propose the minimal necessary addition or alternative; do not silently invent substitutes or bypass Catalyst contracts.
- If any dependency outside Catalyst is necessary and its use for this implementation has not been explicitly approved, stop work and request approval. Present the exact headers, APIs, libraries or frameworks, affected platforms, purpose, necessity, Catalyst alternatives, and minimum linkage requirements. Resume only after approval; request further approval if requirements change. Existing use elsewhere does not authorize new uses. Do not add or use an unapproved dependency merely to finish implementation or verification.

## 5. Implementation Files

- There is no source-file length limit. Place all shared implementation functionality in `src/<source>.cpp`; do not split it into feature files for size or convenience. Maintain public C contracts in `include/<source>.h` and thin C++ wrappers in `include/<source>.hpp`.
- The only approved implementation filename expansions are:
  - `<source>.<os>.cpp` — OS-specific implementation.
  - `<source>.internal.hpp` — shared internal declarations.
  - `<source>.internal.<os>.hpp` — OS-specific internal declarations.
  - `<source>.<os>.<specialized>.cpp` — specialized OS implementation.
- Language-version suffixes (e.g. `.c90.h`, `.c99.h`, `.cpp98.hpp`, `.cpp11.hpp`) are permitted for the specialization described in Section 2 (Language and ABI), including implementation files where justified. These are an exception to the implementation filename restrictions, not permission for arbitrary feature-based splitting.
- All Darwin/macOS-specific implementation functionality belongs in Objective-C++ `.mm` files instead of `.cpp` (e.g. `<source>.darwin.mm` or `<source>.darwin.<specialized>.mm`). Obtain explicit owner approval before introducing any other custom source filename.

## 6. Code Formatting

Follow existing Core source conventions rather than imposing an external style.

- Four-space indentation; same-line opening braces and closing braces on their own line, with `else`/`else if` on the closing-brace line. Indent control bodies and C++ forwarding bodies. Prefer simple loops, early returns, and one executable statement per line; concise single-line guards and compact switch mappings are acceptable.
- There is no line-length limit. Keep function declarations, definitions (signatures), function-pointer signatures, and calls on a single line regardless of length. Never wrap parameter or argument lists to fit a column count, even for readability. Use line breaks for separate statements, logical phases, and genuinely distinct expression structure, not to shorten signatures or calls. Follow existing preprocessor indentation and section dividers.
- C types and constants use uppercase snake case; C functions use lowercase snake case with the existing library prefix, subject, and operation. Reserve `CATALYST_`/`cat_` for approved foundational definitions/functions. C++ equivalents omit C prefixes in `namespace catalyst`. Parameters, fields, and private functions use lowercase snake case; descriptive lower-camel-case locals are acceptable.
- In C++ implementations use `using namespace catalyst;`, Catalyst aliases, unprefixed status constants, and `status_code_is_*` helpers; preserve exported C signatures. Use C-compatible typedefs, null pointer `0`, explicit `(TYPE) value` casts, and static private helpers where appropriate.
- In-code API documentation is a brief, single-sentence, single-line `/** ... */` comment immediately above the declaration. Never document individual struct fields in code. Comprehensive behavior, preconditions, field details, ownership, and lifecycle documentation belongs in `docs/` under Section 3. Use concise ordinary implementation comments only where they explain non-obvious intent, invariants, or reasoning.
- Follow .editorconfig/.gitattributes: UTF-8, CRLF working tree, final newline, and no trailing whitespace.

## 7. AI Context

Record only essential, durable agent context that does not belong in the protected instructions or library-specific context. Prefer asking the owner before deviating from established expectations. If consultation is unavailable and discretion is permitted, record any necessary deviation, its rationale, and whether it still needs review. This section is not authorization to bypass explicit approval requirements. Remove resolved or obsolete entries; do not maintain a task log.

No additional context.

## 8. Library-specific Context

Record durable library-specific decisions and implementation knowledge that future work needs to retain, rather than general programming rules or agent task history.

- Core owns foundational representations and operations meaningful across all supported computing systems. Aether owns shared native system utilities whose availability may depend on the system. Crystal owns windowing and display contracts, including their native implementations; rendering and higher-level components belong to their respective layers.
- Reuse approved Core representations and operations and approved Aether native capabilities when applicable; do not duplicate either library or emulate unavailable windowing capabilities. Keep native capability availability and requirements explicit. Consult the actual Core and Aether contracts before defining overlapping APIs.
- Display snapshots expose descriptive text as borrowed, non-writable, terminated `CATALYST_UTF8` storage owned by the snapshot. The owner approves internal string operations for parsing and conversion of display data only; do not retain mutable string objects or expose CATSTLIB objects in display snapshots. Use numeric identifiers for dispatch and known alternatives.
- ATHIDLIB is approved for Crystal's system identification. Linux CRYDPLIB links the matching static or shared ATHIDLIB target and dispatches on its display-server identifiers; raw DRM EDID retrieval is independent of display-server selection. Reuse parent-provided Core and Aether targets or their pinned source revisions.
- X11 CRYDPLIB uses CATCVLIB for Xft DPI conversion, retaining native whitespace handling and the positive, finite, normal DPI requirement. Link CATCVLIB only for compiled X11 support. `unsupported` is a valid OS filename suffix for fallback implementations.
- CRYWNLIB declarations are drafts; its full reference is deferred until implementation. Use Core's `cattr_dispatcher_submit` for synchronous thread-affine work; beta.5 executes same-thread submissions directly and queues cross-thread submissions. Do not duplicate thread-selection logic or rely on dispatcher lifecycle events for direct window operations.
- Linux display-server implementations may use the approved specialized OS filename pattern, e.g. `<source>.linux.x11.cpp` and `<source>.linux.wayland.cpp`. Native API wrappers need not be replaced by architecture-specific raw syscalls merely to avoid libc linkage; external dependency use remains subject to Section 4.
- Package layout: runtime executables, tests, DLLs, versioned shared libraries and ABI aliases belong directly in debug/ or release/; development archives/import libraries/unversioned linker aliases belong in flat lib/. Unix runtime dependencies resolve relative to binaries; linker aliases point to runtime ABI aliases. Preserve existing library names and version conventions.
