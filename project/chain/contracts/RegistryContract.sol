// SPDX-License-Identifier: MIT
pragma solidity ^0.8.19;

contract RegistryContract {
    struct Anchor {
        bytes32 attrCommit;
        bytes32 policyCommit;
        uint256 attrVer;
        uint256 policyVer;
        uint256 ts;
        bool exists;
    }

    mapping(bytes32 => bytes32) private uidToFog;
    mapping(bytes32 => bytes32) private uidToDomain;
    mapping(bytes32 => Anchor) private uidToAnchor;

    event Registered(
        bytes32 indexed uid,
        bytes32 indexed fogId,
        bytes32 indexed domainId,
        bytes32 attrCommit,
        bytes32 policyCommit,
        uint256 attrVer,
        uint256 policyVer,
        uint256 ts
    );

    function register(
        bytes32 uid,
        bytes32 fogId,
        bytes32 domainId,
        bytes32 attrCommit,
        bytes32 policyCommit,
        uint256 attrVer,
        uint256 policyVer,
        uint256 ts
    ) external {
        uidToFog[uid] = fogId;
        uidToDomain[uid] = domainId;
        uidToAnchor[uid] = Anchor({
            attrCommit: attrCommit,
            policyCommit: policyCommit,
            attrVer: attrVer,
            policyVer: policyVer,
            ts: ts,
            exists: true
        });

        emit Registered(uid, fogId, domainId, attrCommit, policyCommit, attrVer, policyVer, ts);
    }

    function getFog(bytes32 uid) external view returns (bytes32) {
        return uidToFog[uid];
    }

    function isRegistered(bytes32 uid) external view returns (bool) {
        return uidToAnchor[uid].exists;
    }

    function getAnchors(bytes32 uid)
        external
        view
        returns (bytes32 attrCommit, bytes32 policyCommit, uint256 attrVer, uint256 policyVer, uint256 ts)
    {
        Anchor memory anchor = uidToAnchor[uid];
        return (anchor.attrCommit, anchor.policyCommit, anchor.attrVer, anchor.policyVer, anchor.ts);
    }
}
