Import("env")
import gzip
from pathlib import Path

# Ship the page with firmware updates without overwriting LittleFS burn logs.
build = Path(env.subst("$BUILD_DIR"))
build.mkdir(parents=True, exist_ok=True)
page = gzip.compress(Path("src/index.html").read_bytes(), mtime=0)
data = "".join(f"\\x{byte:02x}" for byte in page)
(build / "BoilerPage.h").write_text(f'const char boilerPage[] PROGMEM = "{data}";\n')
env.Append(CPPPATH=[str(build)])
