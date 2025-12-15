FROM ubuntu:latest AS dev

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential cmake \
    gperf bison yacc flex  && \
    apt-get clean && rm -rf /var/lib/apt/lists/*

WORKDIR /workspace
CMD ["bash"]

FROM dev AS build

WORKDIR /workspace

COPY . /workspace

RUN make

FROM ubuntu:latest AS runtime

WORKDIR /workspace

COPY --from=build /workspace /workspace

CMD ["./comp/cgent", "./comp/tests/prog4.cs"]
