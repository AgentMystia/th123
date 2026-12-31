PYTHON ?= $(if $(wildcard ../th123-env/bin/python),../th123-env/bin/python,python3)
COMPILER ?= sp1
MODULE_FLAGS = $(foreach module,$(MODULES),--module $(module))
MATCH_FLAGS = --compiler $(COMPILER) $(MODULE_FLAGS)
IMPORT_CANDIDATE := $(CANDIDATE)
CANDIDATE ?= build/$(COMPILER)/th123.exe
ICON_FILE ?= build/resources/th123.ico

.PHONY: check-inputs progress all compile match rebuild report list diff test test-tools test-cpp test-retail check check-exe check-imports check-directx check-link check-records preview progress-chart check-progress-chart resources check-resources test-resources icon candidate diff-exe drift rich
all: match

compile:
	$(PYTHON) tools/compile.py $(MATCH_FLAGS)

match:
	$(PYTHON) tools/match.py $(MATCH_FLAGS)

rebuild:
	$(PYTHON) tools/match.py $(MATCH_FLAGS) --rebuild

report:
	$(PYTHON) tools/match.py $(MATCH_FLAGS) --json build/match-$(COMPILER).json

list:
	$(PYTHON) tools/match.py $(MATCH_FLAGS) --list

diff:
	$(PYTHON) tools/match.py $(MATCH_FLAGS) --diff $(or $(VA),all)

test-tools:
	$(PYTHON) -m pytest -q

test-cpp:
	$(PYTHON) tools/test_cpp.py $(MATCH_FLAGS)

test-retail:
	$(PYTHON) tools/test_cpp.py $(MATCH_FLAGS) --retail

test: test-tools test-cpp

check-link:
	$(PYTHON) tools/check_link.py --compiler $(COMPILER) $(if $(filter 1,$(SDK)),--sdk)

check-records:
	$(PYTHON) tools/check_link.py --compiler $(COMPILER) $(if $(filter 1,$(SDK)),--sdk) --snapshot config/verified.json

preview:
	$(PYTHON) tools/check_link.py --compiler $(COMPILER) --sdk --snapshot config/verified.json --preview

check: check-inputs match check-link test

resources:
	$(PYTHON) tools/resources.py $(if $(ICON_FILE),--icon "$(ICON_FILE)")

check-resources:
	$(PYTHON) tools/resources.py --check $(if $(ICON_FILE),--icon "$(ICON_FILE)")

icon:
	$(PYTHON) tools/resources.py --extract-icon "$(ICON_FILE)"

test-resources:
	PYTHONPATH=tools $(PYTHON) tools/ci/smoke_resources.py

candidate:
	$(PYTHON) tools/candidate.py --compiler $(COMPILER) --icon "$(ICON_FILE)"

diff-exe:
	$(PYTHON) tools/diff_exe.py "$(CANDIDATE)" --map build/$(COMPILER)/candidate/th123.map

drift:
	$(PYTHON) tools/layout_drift.py build/$(COMPILER)/candidate/th123.map --json build/$(COMPILER)/candidate/drift.json

rich:
	$(PYTHON) tools/rich_header.py "$(CANDIDATE)"

check-imports:
	$(PYTHON) tools/import_layout.py
	$(PYTHON) tools/check_imports.py $(if $(IMPORT_CANDIDATE),"$(IMPORT_CANDIDATE)")

check-directx:
	$(PYTHON) tools/check_directx.py

check-exe:
	$(PYTHON) tools/check_exe.py "$(CANDIDATE)"

check-inputs:
	$(PYTHON) tools/check_inputs.py

progress: report
	$(PYTHON) tools/progress.py build/match-$(COMPILER).json docs/progress.md --snapshot config/verified.json
	$(PYTHON) tools/progress_chart.py

progress-chart:
	$(PYTHON) tools/progress_chart.py

check-progress-chart:
	$(PYTHON) tools/progress_chart.py --check
