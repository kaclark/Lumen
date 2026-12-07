import { build } from "esbuild";
import {
  readFile,
  writeFile,
  mkdir,
  readdir,
  copyFile,
} from "node:fs/promises";
import { createHash } from "node:crypto";
import path from "node:path";
const manifest = JSON.parse(
  await readFile(new URL("./models.json", import.meta.url)),
);
const output = path.resolve(process.argv[2] || "../dist/speech");
const model = `kokoro-${manifest.revision.slice(0, 12)}`;
await mkdir(output, { recursive: true });
if (!process.env.SPEECH_MODELS_ONLY) {
  await build({
    entryPoints: ["worker.js"],
    outfile: path.join(output, "worker.js"),
    bundle: true,
    format: "esm",
    platform: "browser",
    target: "es2022",
    minify: true,
    legalComments: "eof",
    plugins: [
      {
        name: "self-host-kokoro-voices",
        setup(b) {
          b.onLoad({ filter: /kokoro\.js$/ }, async (args) => {
            let contents = await readFile(args.path, "utf8");
            const remote =
              "https://huggingface.co/onnx-community/Kokoro-82M-v1.0-ONNX/resolve/main";
            if (!contents.includes(remote))
              throw Error(
                "Kokoro voice loader changed; review local asset routing.",
              );
            return {
              contents: contents.replaceAll(remote, `/speech/models/${model}`),
              loader: "js",
            };
          });
        },
      },
    ],
  });
  await mkdir(path.join(output, "runtime"), { recursive: true });
  for (const file of await readdir("node_modules/onnxruntime-web/dist")) {
    if (/^ort-wasm.*\.(mjs|wasm)$/.test(file))
      await copyFile(
        "node_modules/onnxruntime-web/dist/" + file,
        path.join(output, "runtime", file),
      );
  }
  for (const pkg of [
    "kokoro-js",
    "@huggingface/transformers",
    "onnxruntime-web",
    "phonemizer",
  ]) {
    const dest = path.join(output, "licenses", pkg.replaceAll("/", "-"));
    await mkdir(dest, { recursive: true });
    for (const file of await readdir("node_modules/" + pkg))
      if (/^(LICENSE|NOTICE)/i.test(file))
        await copyFile(
          "node_modules/" + pkg + "/" + file,
          path.join(dest, file),
        );
  }
}
if (!process.env.SPEECH_SKIP_MODELS)
  for (const file of manifest.files) {
    const dest = path.join(output, "models", model, file.path);
    await mkdir(path.dirname(dest), { recursive: true });
    try {
      const data = await readFile(dest);
      if (
        data.length === file.size &&
        (!file.sha256 ||
          createHash("sha256").update(data).digest("hex") === file.sha256)
      )
        continue;
    } catch {}
    const url = `https://huggingface.co/${manifest.repository}/resolve/${manifest.revision}/${file.path}`;
    let data;
    for (let attempt = 0; attempt < 3; attempt++) {
      try {
        const response = await fetch(url);
        if (!response.ok) throw Error(`${response.status}: ${file.path}`);
        data = Buffer.from(await response.arrayBuffer());
        break;
      } catch (error) {
        if (attempt === 2) throw error;
      }
    }
    if (
      data.length !== file.size ||
      (file.sha256 &&
        createHash("sha256").update(data).digest("hex") !== file.sha256)
    )
      throw Error("Model integrity failed: " + file.path);
    await writeFile(dest, data);
    console.log("Speech asset verified:", file.path, data.length);
  }
await writeFile(
  path.join(output, "provenance.json"),
  JSON.stringify(
    {
      ...manifest,
      packages: JSON.parse(await readFile("package.json", "utf8")).dependencies,
      notes:
        "Neural speech is synthesized on the client. eSpeak NG is used only for phonemization, not as the audible voice. Weights Apache-2.0; see bundled package licenses and upstream sources.",
    },
    null,
    2,
  ),
);
