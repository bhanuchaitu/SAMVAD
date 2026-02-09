# SAMVAD GitFlow Branching Model

#

# Branch Structure:

# main — Production-ready releases (tagged with vX.Y.Z)

# develop — Latest development, integration branch

# feature/\* — New features (branch from develop, merge to develop)

# release/\* — Release preparation (branch from develop, merge to main + develop)

# hotfix/\* — Emergency fixes (branch from main, merge to main + develop)

#

# Workflow:

# 1. New feature:

# git checkout develop

# git checkout -b feature/my-feature

# # ... work ...

# git checkout develop && git merge --no-ff feature/my-feature

#

# 2. Release:

# git checkout develop

# git checkout -b release/1.0.0

# # ... final testing, bump version ...

# git checkout main && git merge --no-ff release/1.0.0

# git tag -a v1.0.0 -m "Release 1.0.0"

# git checkout develop && git merge --no-ff release/1.0.0

#

# 3. Hotfix:

# git checkout main

# git checkout -b hotfix/critical-fix

# # ... fix ...

# git checkout main && git merge --no-ff hotfix/critical-fix

# git tag -a v1.0.1 -m "Hotfix 1.0.1"

# git checkout develop && git merge --no-ff hotfix/critical-fix

#

# Branch Protection Rules (GitHub):

# main: Require PR review, CI passing, no force push

# develop: Require CI passing, no force push

#

# Naming Conventions:

# feature/phase2-raga-json-loader

# feature/ui-jam-station

# release/0.2.0

# hotfix/midi-buffer-overflow
