require("@nomicfoundation/hardhat-ethers");

const path = require("path");

const deployerKey = process.env.DEPLOYER_PRIVATE_KEY || "";
const chainRoot = path.resolve(__dirname, "..");

module.exports = {
  solidity: "0.8.19",
  paths: {
    root: chainRoot,
    sources: path.join(chainRoot, "contracts"),
    artifacts: path.join(__dirname, "artifacts"),
    cache: path.join(__dirname, "cache")
  },
  networks: {
    local: {
      url: "http://127.0.0.1:8545",
      accounts: deployerKey ? [deployerKey] : []
    }
  }
};
