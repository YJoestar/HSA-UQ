# Architecture Diagram Conventions

These conventions apply to the editable sources and generated SVGs in this
directory.

## Evidence and boundaries

- **Implemented** elements are tied to a source file, build target or observed
  runtime path.
- **External** tools and data are outside the HSA-UQ C++ core boundary.
- **Conceptual** roles are labelled as such and are not presented as classes or
  modules that exist in the repository.
- Diagrams do not imply that a workflow is experimentally validated merely
  because its software path is implemented.

## Arrow semantics

| Style | Meaning |
|---|---|
| Solid directed arrow | Compile-time dependency or an observed synchronous call |
| Dashed directed arrow | Runtime message, process invocation, event or data handoff |
| Hollow triangle | UML inheritance/generalization |
| Plain line | Association; ownership/composition is shown only when supported by source |
| Double-headed line | Bidirectional interaction where both directions are implemented |

Each diagram identifies which interpretation applies. An arrow does not imply
dependency-injection, ownership or data mutation unless explicitly labelled.

## Visual language

- **Blue** (`#245A7A`): HSA-UQ application and user-facing operations.
- **Teal** (`#0F766E`): domain calculations and validated assessment results.
- **Amber** (`#C58A32`): external tools, generated inputs or evidence requiring a
  caveat.
- **Slate** (`#607080`): files, neutral services and supporting components.
- **Red**: failure or rejected-input paths only.

Diagrams use the light UI palette for readability on GitHub and remain
self-contained SVGs. Every generated SVG includes a title and description.

## Class diagrams

Class boxes show selected source-backed fields and operations, not a complete
API listing. Visibility markers are omitted. Relationship multiplicity is
included only when known from types or source behavior. Composition is reserved
for explicit value/lifetime ownership; otherwise the diagram uses an
association or dependency.

## Updating the atlas

Regenerate the architecture SVGs from the repository root with:

```powershell
python docs/architecture/source/generate_architecture_atlas.py
```

Editable declarations and layout are in the Python source. The architecture
inventory and catalog document the evidence behind each visual.
