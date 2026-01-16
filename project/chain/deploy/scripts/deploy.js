const fs = require("fs");
const path = require("path");

async function main() {
  const [deployer] = await ethers.getSigners();
  if (!deployer) {
    throw new Error("No deployer account. Set DEPLOYER_PRIVATE_KEY.");
  }

  const Registry = await ethers.getContractFactory("RegistryContract");
  const registry = await Registry.deploy();
  await registry.waitForDeployment();

  const AccessRequest = await ethers.getContractFactory("AccessRequestContract");
  const accessRequest = await AccessRequest.deploy(await registry.getAddress());
  await accessRequest.waitForDeployment();

  const Decision = await ethers.getContractFactory("DecisionContract");
  const decision = await Decision.deploy();
  await decision.waitForDeployment();

  const deployments = {
    network: "local",
    registry: await registry.getAddress(),
    accessRequest: await accessRequest.getAddress(),
    decision: await decision.getAddress(),
    deployer: await deployer.getAddress(),
    ts: new Date().toISOString()
  };

  const outPath = path.resolve(__dirname, "..", "deployments.json");
  fs.writeFileSync(outPath, JSON.stringify(deployments, null, 2));
  console.log(`Deployments written to ${outPath}`);
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
