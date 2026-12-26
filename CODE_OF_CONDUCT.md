# Code of conduct

## This project is built with agentic AI

This repository is the `a2gspu` development fork of [GSSquared](https://github.com/jawaidbazyar2/gssquared), Jawaid Bazyar's Apple II / IIgs emulator. The fork is maintained by Brad Hawthorne and developed primarily by AI coding assistants under his direction. This approach was chosen early and is an established part of the fork.

Our goal is an instrumented emulator that agents and people can use for closed-loop Apple II / IIgs software development, alongside the [Rosetta](https://github.com/BradHawthorne/rosetta) toolchain: build software, run it, inspect the emulated machine, and use the evidence to improve the next build. We disclose how the fork is developed so contributors know what to expect and can focus their efforts on improving it. General debate over whether AI should be used is outside this repository's scope.

## What we need from contributors

The project's largest gap is expert human review. We welcome people who understand the relevant subsystems and can examine the code, question its assumptions, and identify what the tests have missed.

Changes must be validated before acceptance:

- by the native CTest suite (CPU conformance, coverage, cycle counts, the 6522 VIA, and the fork's interface, bus-log and device fixtures), where the logic can be tested without Apple ROMs;
- by the fork's gate stack, which drives the emulator through its headless, CTRL-rail and MCP interfaces and checks discovery, artifacts, snapshots and assertions;
- by device and harness tests that compare observed behavior against datasheets, specifications and published hardware references;
- by CPU-differential comparisons against Rosetta and other references, with known differences classified rather than ignored;
- on real Apple II / IIgs hardware whenever hardware-dependent behavior, timing, or boot claims are affected.

Emulator results are evidence about the emulator. They are not measurements on physical hardware, and a run that reports no detected fault does not by itself prove that the guest program did what was intended.

### How changes are validated

1. **Prediction first.** Before running a test, record the expected outcome and the result that would disprove the claim being tested. These criteria remain part of the record.
2. **A meaningful baseline.** For a bug fix, first run the reproducer without the fix and demonstrate the failure. Repeat that negative control whenever the test harness changes. For new features, establish a baseline and explicit acceptance criteria. Tests that pass both before and after remain useful as regression checks.
3. **Before and after.** Run the same test against the emulator without the change and with it, on the same inputs, ROMs, disks and configuration. Where stock behavior should be unchanged, show that the unarmed boot baselines still match.
4. **The exact version that ships.** Test the revision intended for merge or release on its intended base. Record the revision, configuration, inputs and tested executable. Changes after validation require the affected checks to be repeated.
5. **Adversarial review.** Changes to CPU, MMU, device, timing or control-interface behavior, and release candidates, receive a separate review, kept apart from the implementation work, that attempts to break the code and challenge its supporting claims. Findings are addressed, and affected tests are repeated. This review may itself use AI; the record must identify how it was performed.
6. **Measured hardware claims.** Support hardware claims with measurements from real Apple II / IIgs hardware, or with a published hardware reference that the claim cites. Otherwise, label them as hypotheses and identify the measurement needed to resolve them.
7. **A safe way back.** Before each hardware test, document how to restore a known-good disk image, and record its checksum. End the test by restoring that image and verifying its checksum.
8. **Preserved evidence.** Keep predictions, logs, and results unchanged. Add corrections as dated notes rather than rewriting the original record.

Tests establish behavior under the conditions exercised. Expert review can uncover missing cases, faulty assumptions, unnecessary complexity, and better designs.

Useful contributions include:

- identifying incorrect, unclear, or unnecessarily complicated code and explaining the problem;
- submitting fixes, tests, or documentation corrections;
- identifying claims whose supporting evidence is insufficient.

A clear defect report is valuable on its own. You do not need to provide replacement code to raise a technical concern.

Human review and contributions are welcome throughout the project. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Critics are welcome

Even the strongest critics of AI-written code are welcome here, provided they follow this code of conduct and work toward the same goal: a faithful, well-instrumented Apple II / IIgs emulator.

Specific criticism helps us improve. Better implementations are welcome regardless of who or what wrote the existing code. Improvements may include closer hardware fidelity, lower resource use, faster execution, corrected behavior, broader test coverage, or clearer design.

Contributions are evaluated under the same validation standards. Support performance claims with measurements, correctness claims with evidence, and maintainability claims with a clear technical explanation. A human contribution that measurably improves on AI-written code replaces it: that is how critics can reduce the project's reliance on AI.

## Not a soapbox

This repository is not a soapbox for opinion or politics. The only considerations of merit are substance: building, testing, documenting, and improving a faithful, well-instrumented Apple II / IIgs emulator. General arguments about AI, political debates, and personal disputes are outside its scope.

Comments whose sole purpose is to object to the use of AI will be closed or moderated. Specific technical criticism of AI-written code is encouraged.

## How we work together

- Ground technical discussion in code, measurements, evidence, and clear reasoning.
- Make criticism specific. Identify the file, line, test, behavior, or claim at issue and explain the concern. Suggest a remedy where you can.
- Explain defects rather than applying labels such as "AI slop." A label alone gives contributors nothing they can investigate or fix.
- Be patient with questions and differing levels of experience.
- Do not harass, insult, or personally attack others.

Maintainers decide what is on topic and how these rules are applied. They may close discussions or pull requests, remove comments, or restrict participation when necessary. These are project moderation decisions and do not require continued debate.

Repeating a closed argument elsewhere without new technical evidence may be treated as a continuation of the same discussion. New evidence about a technical issue remains welcome.

## Attribution

The emulator core, models, and UI are the work of Jawaid Bazyar and the upstream [GSSquared](https://github.com/jawaidbazyar2/gssquared) contributors. This fork adds instrumentation and keeps its own changes here; it does not push changes or open pull requests upstream. For the canonical emulator and its releases, see the upstream project.

## Contact

Raise conduct concerns with the fork's maintainer, Brad Hawthorne, at [brad@aii.gs](mailto:brad@aii.gs).
