-- Reconstructed best-match from OpenVSRO GlobalManager/ServiceManagerAccount.cpp:96-103,145
-- mirroring official SRO_VT_ACCOUNT.dbo._CertifyUser (Division 20/29 SMC login path).
-- NOTE: Original publisher-key/division-20/29 rules are not in OpenVSRO or vSRO 1.188.
-- Returns SM_CERTIFY_ROW compatible columns: {dwID INT, bySecurity TINYINT, sec_content TINYINT, pad TINYINT}.
-- Compatible with SQL Server 2008+.
USE [SRO_VT_ACCOUNT]
GO

IF OBJECT_ID(N'[dbo].[_CertifyUser_For_SMC]', N'P') IS NOT NULL
    DROP PROCEDURE [dbo].[_CertifyUser_For_SMC];
GO

CREATE PROCEDURE [dbo].[_CertifyUser_For_SMC]
    @szUserID   VARCHAR(25),
    @szPassword VARCHAR(50),
    @szSSNumber VARCHAR(32)
AS
BEGIN
    SET NOCOUNT ON;

    DECLARE @nUserJID    INT;
    DECLARE @sec_primary TINYINT;
    DECLARE @sec_content TINYINT;
    SET @nUserJID    = 0;
    SET @sec_primary = 0;
    SET @sec_content = 0;

    SELECT @nUserJID = [JID], @sec_primary = [sec_primary], @sec_content = [sec_content]
    FROM [dbo].[TB_User] WITH (NOLOCK)
    WHERE [StrUserID] = @szUserID AND [password] = @szPassword;

    IF (@nUserJID = 0 OR @nUserJID IS NULL OR @@ERROR <> 0 OR @@ROWCOUNT = 0)
    BEGIN
        SELECT CONVERT(INT, 0), CONVERT(TINYINT, 0), CONVERT(TINYINT, 0), CONVERT(SMALLINT, 0);
        RETURN;
    END

    SELECT @nUserJID, @sec_primary, @sec_content, CONVERT(SMALLINT, 0);
END
GO
