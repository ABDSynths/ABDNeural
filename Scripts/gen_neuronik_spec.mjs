/**
 * @file gen_neuronik_spec.mjs
 * @brief Rebuilds the NEURONiK contracts from the parameter contract the build
 *        exports (WebUI/generated/parameters.generated.json):
 *
 *          - ABDShared/Contracts/neuronik_parameter_spec.json  (132 parameters)
 *          - ABDShared/Contracts/neuronik.json                (softsynth profile)
 *
 * The profile is built FROM the spec, so the two cannot say different numbers.
 *
 * Writing is explicit, because the files live in another repo and a build must
 * not leave a dirty tree without saying so:
 *
 *   node Scripts/gen_neuronik_spec.mjs            report the changes, write nothing
 *   node Scripts/gen_neuronik_spec.mjs --write    list the changes, then write
 *   node Scripts/gen_neuronik_spec.mjs --check    exit 1 if anything is stale
 *
 * The semantic fields (group, semanticRole, shortName, unit) are NOT in the
 * build artifact. They live in the committed spec and are carried by id. A new
 * id with no entry fails the run and prints the skeleton to fill.
 */
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const flags = process.argv.slice(2);
const write = flags.includes('--write');
const checkOnly = flags.includes('--check');

const ARTIFACT = resolve(root, 'WebUI/generated/parameters.generated.json');
const SPEC = resolve(root, '../ABDShared/Contracts/neuronik_parameter_spec.json');
const IDENTITY = resolve(root, '../ABDShared/Contracts/neuronik.json');

const artifact = JSON.parse(readFileSync(ARTIFACT, 'utf8'));
const current = JSON.parse(readFileSync(SPEC, 'utf8'));
const semanticById = new Map(current.parameters.map((p) => [p.id, p]));

/** Type and curve that the descriptor implies. */
function describe(descriptor) {
  const hasChoices = Array.isArray(descriptor.choices) && descriptor.choices.length > 0;
  let type = 'continuous';
  if (descriptor.kind === 'bool') type = 'boolean';
  else if (hasChoices) type = 'choice';
  else if (descriptor.minValue < 0) type = 'bipolar';
  const curve = type === 'bipolar' ? 'SymBipolar' : descriptor.skew !== 1 ? 'Pow' : 'Linear';
  return { type, curve };
}

const missing = [];
const parameters = artifact.parameters.map((descriptor) => {
  const before = semanticById.get(descriptor.id);
  if (!before) {
    missing.push(descriptor.id);
    return null;
  }
  const { type, curve } = describe(descriptor);
  // The artifact owns the numbers, the name, the type and the curve. Everything
  // else (group, semanticRole, shortName, unit, wire, modDestId) is carried
  // over from the committed entry. `scope` and `cc` are gone: the first was
  // always 'global' and the second always null, and nothing reads either.
  const { scope, cc, ...rest } = before;
  const entry = { ...rest, id: descriptor.id, name: descriptor.name, type,
    min: descriptor.minValue, max: descriptor.maxValue, default: descriptor.defaultValue, curve };
  const hasChoices = Array.isArray(descriptor.choices) && descriptor.choices.length > 0;
  if (type === 'choice' && hasChoices) entry.choices = [...descriptor.choices];
  else delete entry.choices;
  return entry;
});

const artifactIds = new Set(artifact.parameters.map((p) => p.id));
const stale = current.parameters.map((p) => p.id).filter((id) => !artifactIds.has(id));

if (missing.length > 0 || stale.length > 0) {
  for (const id of missing) {
    const d = artifact.parameters.find((p) => p.id === id);
    console.error(`missing semantic entry for new parameter: ${id}`);
    console.error('  copy this into parameters[], then fill group/semanticRole/shortName/unit:');
    console.error(`  ${JSON.stringify({ id, name: d.name, group: 'TODO', semanticRole: 'TODO', shortName: 'TODO', unit: 'normalized', wire: 'None', wireCodec: 'Value' })}`);
  }
  for (const id of stale) console.error(`spec has a parameter the build no longer exports: ${id}`);
  console.error('Add or remove the entry, then run again.');
  process.exit(1);
}

/** Spec group -> profile function id. One group, one function, no exceptions. */
const GROUP_FUNCTION = {
  Master: 'master', Engine: 'engine', Oscillator: 'oscillator', Resonator: 'resonator',
  'Amp Envelope': 'amp_envelope', Filter: 'filter', 'Filter Envelope': 'filter_envelope',
  'FX Bus': 'fx_bus', 'FX Fixed': 'fx_fixed', MIDI: 'midi', Performance: 'performance',
  LFO: 'lfo', 'Mod Matrix': 'mod_matrix',
};

const UI_TYPE = { choice: 'Segmented', boolean: 'Switch' };

/**
 * The profile repeats every spec parameter as a control. That copy is generated
 * here, never typed: id, name, range, default, unit and options come from the
 * spec. `index` is gone (nobody reads it) and the UI type is kept from the old
 * control (new ones default by spec type).
 */
function syncProfile(contract, specParameters) {
  const used = new Set();
  for (const fn of contract.functions) {
    const controls = specParameters.filter((p) => GROUP_FUNCTION[p.group] === fn.id);
    if (controls.length === 0) throw new Error(`function ${fn.id} has no spec parameters`);
    fn.controls = controls.map((p) => {
      used.add(p.id);
      const before = fn.controls.find((c) => c.name === p.name);
      const control = { name: p.name, semanticRole: p.semanticRole,
        type: before?.type ?? UI_TYPE[p.type] ?? 'Knob', controlMethod: before?.controlMethod ?? 'MANUAL',
        minVal: p.min, maxVal: p.max, defaultVal: p.default, unit: p.unit };
      if (p.choices) control.options = [...p.choices];
      return control;
    });
  }
  const lost = specParameters.filter((p) => !used.has(p.id)).map((p) => p.id);
  if (lost.length > 0) throw new Error(`parameters with no profile function: ${lost.join(', ')}`);
  return contract;
}

const nextSpec = { ...current, totalParameters: parameters.length, parameters };
const specText = `${JSON.stringify(nextSpec, null, 2)}\n`;

const identityBefore = JSON.parse(readFileSync(IDENTITY, 'utf8'));
const identity = syncProfile(structuredClone(identityBefore), parameters);
const identityText = `${JSON.stringify(identity, null, 2)}\n`;

const SPEC_FIELDS = ['name', 'type', 'min', 'max', 'default', 'curve', 'choices'];
// El perfil repite lo que la spec gobierna (minVal <- min, options <- choices...).
// Por eso esos campos no se informan aparte: la linea de la spec ya los dice.
// Solo `type` y `controlMethod` se conservan del fichero anterior y la spec no los
// dicta, asi que un cambio ahi es la unica linea que hay que anadir.
const CONTROL_OWN_FIELDS = ['type', 'controlMethod'];

/** Una linea por parametro; el perfil solo cuando cambia lo que la spec no gobierna. */
function changes() {
  const lines = [];
  const profile = new Map();   // id de parametro -> cambios que solo son del perfil
  const idOf = (name) => parameters.find((p) => p.name === name)?.id ?? name;

  for (const fn of identity.functions) {
    const before = identityBefore.functions.find((f) => f.id === fn.id);
    if (!before || before.controls.length !== fn.controls.length) { lines.push(`${fn.id}: control count changed`); continue; }
    for (const [i, control] of fn.controls.entries()) {
      const old = before.controls[i];
      for (const field of CONTROL_OWN_FIELDS) {
        if (JSON.stringify(old[field]) === JSON.stringify(control[field])) continue;
        const id = idOf(control.name);
        profile.set(id, [...(profile.get(id) ?? []),
          `${field} ${JSON.stringify(old[field])} -> ${JSON.stringify(control[field])}`]);
      }
    }
  }

  const emit = (id, parts) => {
    const own = profile.get(id);
    profile.delete(id);
    if (own) parts.push(`perfil ${own.join(', ')}`);
    if (parts.length > 0) lines.push(`${id}: ${parts.join('; ')}`);
  };

  for (const [i, param] of parameters.entries()) {
    const before = current.parameters[i];
    if (!before || before.id !== param.id) { lines.push(`${param.id}: new parameter`); continue; }
    emit(param.id, SPEC_FIELDS
      .filter((field) => JSON.stringify(before[field]) !== JSON.stringify(param[field]))
      .map((field) => `${field} ${JSON.stringify(before[field])} -> ${JSON.stringify(param[field])}`));
  }

  for (const [id, own] of profile) lines.push(`${id}: perfil ${own.join(', ')}`);
  if (current.parameters.length !== parameters.length) lines.push(`parameter count ${current.parameters.length} -> ${parameters.length}`);
  return lines;
}

const specChanged = specText !== readFileSync(SPEC, 'utf8');
const profileChanged = identityText !== readFileSync(IDENTITY, 'utf8');
const diff = changes();

for (const line of diff) console.log(`  ${line}`);

if (checkOnly) {
  if (specChanged || profileChanged) {
    console.error(`contracts are stale (${diff.length} changes): run node Scripts/gen_neuronik_spec.mjs --write`);
    process.exit(1);
  }
  console.log(`contracts up to date: ${parameters.length} parameters, ${identity.functions.length} functions`);
  process.exit(0);
}

if (!write) {
  if (diff.length > 0) {
    console.error(`dry run: ${diff.length} changes, nothing written. Add --write to apply them.`);
    process.exit(1);
  }
  console.log(`contracts up to date: ${parameters.length} parameters, ${identity.functions.length} functions`);
  process.exit(0);
}

writeFileSync(SPEC, specText, 'utf8');
writeFileSync(IDENTITY, identityText, 'utf8');
console.log(`wrote ${parameters.length} parameters to ${SPEC}`);
console.log(`wrote ${identity.functions.length} functions to ${IDENTITY}`);
