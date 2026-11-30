FROM node:22-bookworm-slim AS build
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci --no-audit --no-fund
COPY . .
RUN npm run build
FROM node:22-bookworm-slim AS api
WORKDIR /app
COPY --from=build /app /app
RUN mkdir -p /catalog && chown node:node /catalog
USER node
CMD ["npm","start"]
FROM caddy:2-alpine AS gateway
COPY --from=build /app/dist /srv
COPY infrastructure/Caddyfile /etc/caddy/Caddyfile
