# SAMVAD Test Suite

Labeled audio and MIDI test files for accuracy validation.

## Structure

```
test-suite/
├── midi/
│   ├── western/
│   │   ├── triads/           # Basic triad test files
│   │   ├── sevenths/         # 7th chord test files
│   │   ├── extensions/       # 9th, 11th, 13th test files
│   │   ├── progressions/     # Common chord progressions
│   │   └── edge_cases/       # Difficult/ambiguous cases
│   └── indian/
│       ├── ragas/            # Raga-labeled MIDI sequences
│       ├── gamakas/          # Gamaka pattern MIDI files
│       └── phrases/          # Pakad phrase test files
├── audio/
│   ├── western/              # Labeled audio recordings
│   └── indian/               # Labeled Indian classical recordings
├── labels/
│   ├── western_ground_truth.csv
│   └── indian_ground_truth.csv
└── README.md
```

## Ground Truth Format

### Western (CSV)

```csv
file,start_time,end_time,chord,key,confidence_expected
triads/c_major.mid,0.0,2.0,Cmaj,C,1.0
progressions/ii_V_I.mid,0.0,1.0,Dm7,C,0.95
```

### Indian (CSV)

```csv
file,raga,tradition,tonic,confidence_expected,expert_count
ragas/yaman_01.mid,yaman,hindustani,C,0.90,3
ragas/bhairav_01.mid,bhairav,hindustani,C,0.85,3
```

## Contributing

Test files should include:

- Clear labeling (filename convention: `{type}_{descriptor}_{number}.mid`)
- Ground truth annotation in the labels/ CSV
- Expert consensus (minimum 3 experts for Indian classical)
