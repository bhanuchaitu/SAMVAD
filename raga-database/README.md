# SAMVAD Raga Database

Community-contributed database of raga definitions for the SAMVAD detection system.

## Structure

```
raga-database/
├── schema/
│   └── raga_schema.json      # JSON Schema for validation
├── ragas/
│   ├── hindustani.json        # Hindustani ragas (20 initial)
│   └── carnatic.json          # Carnatic ragas (coming soon)
└── README.md
```

## Schema

Each raga entry follows `schema/raga_schema.json` and includes:

- `raga_id` — Unique identifier
- `arohana` / `avarohana` — Ascending/descending scales
- `varjya_swaras` — Forbidden notes
- `vadi` / `samvadi` — Primary/secondary notes
- `pakad_phrases` — Characteristic melodic phrases
- `gamaka_patterns` — Ornament patterns with cents deviation
- `metadata` — Time, rasa, jati, similar ragas

## Contributing

1. Fork this repository
2. Add or modify ragas in the appropriate JSON file
3. Validate against `schema/raga_schema.json`
4. Submit a pull request with:
   - Source reference (treatise, guru, recording)
   - At least 2 pakad phrases
   - Correct varjya_swaras

## Validation

```bash
# Install ajv-cli for JSON Schema validation
npm install -g ajv-cli
ajv validate -s schema/raga_schema.json -d "ragas/*.json" --spec=draft7
```
