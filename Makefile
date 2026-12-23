.PHONY: web web-firmware web-site web-serve test-web

web: web-firmware web-site

# Build the web firmware into build-web/ (reads settings from the config partition).
web-firmware:
	SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.web.defaults" scripts/idf.sh -B build-web set-target esp32s3
	SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.web.defaults" scripts/idf.sh -B build-web build

web/node_modules: web/package-lock.json
	cd web && npm ci --no-audit --no-fund
	touch web/node_modules
web-site: web/node_modules
	cd web && node build.mjs ../build-web
test-web: web/node_modules
	cd web && npm test
web-serve:
	python3 -m http.server 8000 --bind 127.0.0.1 --directory dist/web
