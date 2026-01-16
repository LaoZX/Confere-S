// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

contract DecisionContract {
    event DecisionRecorded(
        bytes32 indexed reqId,
        bool decision,
        uint256 reasonCode,
        uint256 subjectVer,
        uint256 policyVer,
        bytes32 decisionHash,
        bytes sigTEE,
        uint256 ts
    );

    function submitDecision(
        bytes32 reqId,
        bool decision,
        uint256 reasonCode,
        uint256 subjectVer,
        uint256 policyVer,
        bytes32 decisionHash,
        bytes calldata sigTEE,
        uint256 ts
    ) external {
        emit DecisionRecorded(
            reqId,
            decision,
            reasonCode,
            subjectVer,
            policyVer,
            decisionHash,
            sigTEE,
            ts
        );
    }
}
