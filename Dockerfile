ARG EMSCRIPTEN_IMAGE=emscripten/emsdk:7.0.1@sha256:73aece2e0ab748487945ad117b79fc4d277e9f656e54fc800a9b1a0a6562715b
FROM ${EMSCRIPTEN_IMAGE} AS build
WORKDIR /src
COPY scripts/ scripts/
COPY src/ src/
COPY vendor/ vendor/
COPY gameplay/ gameplay/
COPY web/ web/
RUN bash scripts/build.sh
FROM python:3.13-alpine@sha256:9ef1a599f863231c3d91e941389bfdc4a2d6070557243d54df1a4e57015b960e
WORKDIR /app
COPY --from=build /src/dist/ dist/
COPY server/ server/
RUN mkdir /data && chown 65534:65534 /data
USER 65534:65534
ENV PORT=8080 DATA_DIR=/data PYTHONDONTWRITEBYTECODE=1
EXPOSE 8080
HEALTHCHECK --interval=5s --timeout=3s --start-period=10s --retries=6 CMD ["python", "-c", "import urllib.request; urllib.request.urlopen('http://127.0.0.1:8080/api/health', timeout=2)"]
CMD ["python", "server/app.py"]
