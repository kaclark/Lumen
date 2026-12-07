ARG EMSCRIPTEN_VERSION=7.0.1
FROM emscripten/emsdk:${EMSCRIPTEN_VERSION} AS build
WORKDIR /src
COPY scripts/ scripts/
COPY src/ src/
COPY vendor/ vendor/
COPY gameplay/ gameplay/
COPY web/ web/
RUN bash scripts/build.sh
FROM python:3.13-alpine
WORKDIR /app
COPY --from=build /src/dist/ dist/
COPY server/ server/
RUN mkdir /data && chown 65534:65534 /data
USER 65534:65534
ENV PORT=8080 DATA_DIR=/data PYTHONDONTWRITEBYTECODE=1
EXPOSE 8080
HEALTHCHECK --interval=5s --timeout=3s --start-period=10s --retries=6 CMD ["python", "-c", "import urllib.request; urllib.request.urlopen('http://127.0.0.1:8080/api/health', timeout=2)"]
CMD ["python", "server/app.py"]
