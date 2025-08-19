interface SeedResponse {
    type: "SeedResponse",
    blobs: ({name: string, blob: Blob}|File)[]
}
interface SeedRequest {
    type: "SeedRequest"
}
