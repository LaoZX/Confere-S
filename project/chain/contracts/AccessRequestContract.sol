// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

interface IRegistryContract {
    function isRegistered(bytes32 uid) external view returns (bool);
    function getFog(bytes32 uid) external view returns (bytes32);
}

contract AccessRequestContract {
    IRegistryContract public registry;

    event AccessRequested(
        bytes32 indexed reqId,
        bytes32 indexed subjectUid,
        bytes32 indexed objectUid,
        bytes32 action,
        bytes32 fogId,
        bytes32 ctxHash,
        uint256 ts
    );

    constructor(address registryAddr) {
        registry = IRegistryContract(registryAddr);
    }

    function submitRequest(
        bytes32 reqId,
        bytes32 subjectUid,
        bytes32 objectUid,
        bytes32 action,
        bytes32 ctxHash,
        uint256 ts
    ) external {
        require(registry.isRegistered(subjectUid), "subject not registered");
        require(registry.isRegistered(objectUid), "object not registered");

        bytes32 fogId = registry.getFog(objectUid);
        emit AccessRequested(reqId, subjectUid, objectUid, action, fogId, ctxHash, ts);
    }
}
